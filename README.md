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
