#!/usr/bin/env python3
"""Check a local 7.3.5 worldserver's greetings without logging into an account.

Run with worldserver up. One instance connection intentionally stays silent
and should produce one greeting timeout in the network log.
"""

import argparse
import socket
import struct
import threading
import time
from concurrent.futures import ThreadPoolExecutor


SERVER_HELLO = b"WORLD OF WARCRAFT CONNECTION - SERVER TO CLIENT\n"
CLIENT_HELLO = b"WORLD OF WARCRAFT CONNECTION - CLIENT TO SERVER\n"


def read_exact(sock, count):
    data = bytearray()
    while len(data) < count:
        chunk = sock.recv(count - len(data))
        if not chunk:
            raise EOFError(f"Connection closed after {len(data)} of {count} bytes")
        data.extend(chunk)
    return data


def read_greeting(sock):
    if read_exact(sock, len(SERVER_HELLO)) != SERVER_HELLO:
        raise ValueError("Unexpected worldserver greeting")


def check_challenge(port, verbose=True):
    start = time.monotonic()
    with socket.create_connection(("127.0.0.1", port), timeout=4) as sock:
        read_greeting(sock)
        elapsed = time.monotonic() - start
        # TCP may deliver the reply in more than one read.
        sock.sendall(CLIENT_HELLO[:12])
        time.sleep(0.05)
        sock.sendall(CLIENT_HELLO[12:])
        size, opcode = struct.unpack("<IH", read_exact(sock, 6))
        if (size, opcode) != (51, 0x3048):  # SMSG_AUTH_CHALLENGE
            raise ValueError(f"Unexpected packet {opcode:#x} of size {size} on port {port}")
        read_exact(sock, size - 2)
        if verbose:
            print(f"Port {port} greeted in {elapsed * 1000:.0f} ms and sent the auth challenge")


def check_concurrent_connections(world_port, instance_port):
    # The default single network thread serves both listeners. Exercise
    # overlapping accepts even when the two ports have different greeting delays.
    ready = threading.Barrier(2, timeout=5)

    def connect(port):
        ready.wait()
        check_challenge(port, verbose=False)

    with ThreadPoolExecutor(max_workers=2) as pool:
        for _ in range(20):
            list(pool.map(connect, (world_port, instance_port)))
    print("Both listeners completed 20 simultaneous pairs of handshakes")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--world-port", type=int, default=8085)
    parser.add_argument("--instance-port", type=int, default=8086)
    args = parser.parse_args()

    check_concurrent_connections(args.world_port, args.instance_port)

    with socket.create_connection(("127.0.0.1", args.instance_port), timeout=4) as silent:
        read_greeting(silent)
        start = time.monotonic()
        # Other clients must still make progress on the same network thread.
        check_challenge(args.world_port)
        check_challenge(args.instance_port)
        silent.settimeout(13)
        if silent.recv(1):
            raise ValueError("Server sent more data without receiving a client greeting")
        elapsed = time.monotonic() - start
        if not 9 <= elapsed <= 13:
            raise ValueError(f"Unexpected greeting timeout after {elapsed:.1f} seconds")
        print(f"Silent instance connection closed after {elapsed:.1f} seconds")

    check_challenge(args.instance_port)


if __name__ == "__main__":
    main()
