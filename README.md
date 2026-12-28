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

The client keeps its realm connection open and makes a second TCP connection to worldserver when you enter the world. The default ports are 8085 and 8086. While the loading screen is stuck, run `ss --info -tn '( sport = :8086 )'` on the Linux server. If the counters stay at 48 bytes sent and no bytes received, worldserver is waiting for the client's greeting. It has yet to load the character.

Run [the handshake check](contrib/check_world_handshake.py) with `python3 contrib/check_world_handshake.py` on the server if it listens on localhost. It intentionally leaves one connection silent for ten seconds and checks that other clients can still exchange greetings. Use `--world-port` and `--instance-port` for custom ports.

The instance greeting waits 100 ms by default. To test a different delay, set `Network.InstanceGreetingDelay` in `worldserver.conf` and restart worldserver. For a trace of connection attempts and client loading screens, enable `Logger.network=2,Server` temporarily and check `Server.log`.
