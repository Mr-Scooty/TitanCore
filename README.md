# TitanCore

## Introduction
TitanCore is an open-source game server application and framework designed for hosting massively multiplayer online role-playing games (MMORPGs), and it is based on the popular MMORPG, World of Warcraft (WoW) and seeks to recreate the gameplay experience of the final patch (7.3.5) of the Legion expansion.

The project is a fork of [TrinityCore](https://github.com/TrinityCore/TrinityCore).

## Status
**Pre-alpha**

Expect instability and incomplete content. Simulated player sessions have exercised the starter routes below on the server. They still need playthroughs with the 7.3.5 client.

## Testing starter characters

Back up your databases before starting the rebuilt worldserver with updates enabled. The Wandering Isle updates replace stock spawns on map 860. Review local changes to those spawns first. Use fresh characters with GM mode off.

| Character | Ability checklist | Quest route and recovery tests |
| --- | --- | --- |
| Pandaren Monk | [All three specializations, levels 1–20](doc/Monk-1-20.md) | [The Wandering Isle and both faction choices](doc/Wandering-Isle.md) |
| Death Knight | [Blood, Frost and Unholy, levels 55–60](doc/Death-Knight-55-60.md) | [The Scarlet Enclave, Light's Hope, Acherus and both capitals](doc/Death-Knight-Starter.md) |

After updating, run the read-only [spell checks](contrib/check_starter_spells.sql), [island checks](contrib/check_wandering_isle.sql) and [Death Knight campaign checks](contrib/check_death_knight_start.sql) against the world database. Each query should return zero rows.

## Checking a stalled character login

The client keeps its realm connection open and makes a second TCP connection to worldserver when you enter the world. Attempts 1, 3 and 5 use `InstanceServerPort` (default 8086). Attempts 2 and 4 open a new connection to the port advertised in `auth.realmlist` (default 8085). Both listeners require the same instance authentication. If you use a proxy, route both ports to the same worldserver.

Worldserver waits one second before retrying a failure reported by the client. If the client stays silent, worldserver retries after 15 seconds. The final error identifies how the last attempt ended. A missing `Network.InstanceGreetingDelay` setting uses the 100 ms default for the instance listener.

To trace a failure, temporarily set `Logger.network=2,Server` in `worldserver.conf` and restart worldserver. Start from a fresh realm login. Enter the world, use **Log Out**, then try another character. In `Server.log`, check the first requested address and port, the accepted connection, the client greeting and the start of character loading. On Linux, `ss --info -tn '( sport = :8085 or sport = :8086 )'` shows both listeners' connections. A connection that stays at 48 bytes sent and zero received is still waiting for the client greeting.

If worldserver listens on localhost, run [the handshake check](contrib/check_world_handshake.py) with `python3 contrib/check_world_handshake.py`. It tests simultaneous connections to both listeners and intentionally leaves one connection silent for ten seconds. Use `--world-port` and `--instance-port` for custom ports.
