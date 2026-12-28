/*
 * Copyright (C) 2008-2018 TrinityCore <https://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __ASYNCACCEPT_H_
#define __ASYNCACCEPT_H_

#include "IoContext.h"
#include "IpAddress.h"
#include "Log.h"
#include <boost/asio/ip/tcp.hpp>
#include <functional>
#include <atomic>
#include <utility>

using boost::asio::ip::tcp;

#define TRINITY_MAX_LISTEN_CONNECTIONS boost::asio::socket_base::max_listen_connections

class AsyncAcceptor
{
public:
    typedef void(*AcceptCallback)(tcp::socket&& newSocket, uint32 threadIndex);
    using AcceptTarget = std::pair<tcp::socket::executor_type, uint32>;

    AsyncAcceptor(Trinity::Asio::IoContext& ioContext, std::string const& bindIp, uint16 port) :
        _acceptor(ioContext), _endpoint(Trinity::Net::make_address(bindIp), port), _closed(false)
    {
    }

    template<class T>
    void AsyncAccept();

    template<AcceptCallback acceptCallback>
    void AsyncAcceptWithCallback()
    {
        // Realm and instance listeners can select the same network thread.
        // Share only its executor. Asio gives each pending accept its own socket.
        AcceptTarget target = _selectTarget ? _selectTarget() : AcceptTarget{ _acceptor.get_executor(), 0 };
        _acceptor.async_accept(target.first, [this, threadIndex = target.second](boost::system::error_code error, tcp::socket socket)
        {
            if (!error)
            {
                try
                {
                    socket.non_blocking(true);
                    acceptCallback(std::move(socket), threadIndex);
                }
                catch (boost::system::system_error const& err)
                {
                    TC_LOG_INFO("network", "Failed to initialize client's socket %s", err.what());
                }
            }

            if (!_closed)
                this->AsyncAcceptWithCallback<acceptCallback>();
        });
    }

    bool Bind()
    {
        boost::system::error_code errorCode;
        _acceptor.open(_endpoint.protocol(), errorCode);
        if (errorCode)
        {
            TC_LOG_INFO("network", "Failed to open acceptor %s", errorCode.message().c_str());
            return false;
        }

#if TRINITY_PLATFORM != TRINITY_PLATFORM_WINDOWS
        // After closing a silent client, TIME_WAIT can outlive a quick restart.
        _acceptor.set_option(tcp::acceptor::reuse_address(true), errorCode);
        if (errorCode)
            TC_LOG_WARN("network", "Could not set SO_REUSEADDR on port %u: %s", _endpoint.port(), errorCode.message().c_str());
#endif

        _acceptor.bind(_endpoint, errorCode);
        if (errorCode)
        {
            TC_LOG_INFO("network", "Could not bind to %s:%u %s", _endpoint.address().to_string().c_str(), _endpoint.port(), errorCode.message().c_str());
            return false;
        }

        _acceptor.listen(TRINITY_MAX_LISTEN_CONNECTIONS, errorCode);
        if (errorCode)
        {
            TC_LOG_INFO("network", "Failed to start listening on %s:%u %s", _endpoint.address().to_string().c_str(), _endpoint.port(), errorCode.message().c_str());
            return false;
        }

        return true;
    }

    void Close()
    {
        if (_closed.exchange(true))
            return;

        boost::system::error_code err;
        _acceptor.close(err);
    }

    void SetTargetSelector(std::function<AcceptTarget()> selectTarget) { _selectTarget = std::move(selectTarget); }

private:
    tcp::acceptor _acceptor;
    tcp::endpoint _endpoint;
    std::atomic<bool> _closed;
    std::function<AcceptTarget()> _selectTarget;
};

template<class T>
void AsyncAcceptor::AsyncAccept()
{
    _acceptor.async_accept([this](boost::system::error_code error, tcp::socket socket)
    {
        if (!error)
        {
            try
            {
                std::make_shared<T>(std::move(socket))->Start();
            }
            catch (boost::system::system_error const& err)
            {
                TC_LOG_INFO("network", "Failed to retrieve client's remote address %s", err.what());
            }
        }

        if (!_closed)
            this->AsyncAccept<T>();
    });
}

#endif /* __ASYNCACCEPT_H_ */
