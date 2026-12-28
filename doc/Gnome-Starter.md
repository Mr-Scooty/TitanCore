# Gnome starting campaign in Legion 7.3.5

The route covers the 37 quests in category 6457, from Nevin Twistwrench in Gnomeregan through On to Kharanos. Each character takes 23 common quests and one pair of class quests. Bound for Kharanos (26380) is an optional delivery on the road. Gnome Death Knights start in the [Scarlet Enclave](Death-Knight-Starter.md).

## Setup

Rerun CMake so the build includes `zone_dun_morogh_area_new_tinkertown.cpp`. Build worldserver with Eastern Kingdoms scripts and apply the world updates through [2026_12_28_20_world.sql](../sql/updates/world/master/2026_12_28_20_world.sql). The update retains boulder spawn 200360 and its addon in Frostmane Hold. It removes 27 overlapping copies at the same coordinates in TDB 735.00.

Run [check_gnome_start.sql](../contrib/check_gnome_start.sql) against the updated world database. All result sets should be empty. The checks cover quest relationships, objectives, class masks, turn-in markers, prerequisites and script bindings. Use a fresh non-GM character with normal experience rates for the gameplay checks.

## Route to test

1. **Gnomeregan** (27670, 28167, 27671, 28169, 27635, 27674). Kill six Crazed Leper Gnomes and report to Carvo. Rescue six different survivors with the beacon. Follow the operative to Gaffer Coilspring. Exit a Sanitron early, then board another. Only a finished ride should remove Irradiated and grant credit. Check the cannon effects, landing by Braggle and technician reaction. Ask Torben to send you to the surface.
2. **Class introduction**. Nevin should offer only the appropriate first quest below. Confirm that the trainer offers the second and that it unlocks The Fight Continues. Follow the Hunter guide all the way to Muffinus. Verify that a Monk can see Xi.
3. **New Tinkertown** (26208, 26566, 26222). Stay by the holo-table for the briefing. Visit Grindspark and loot seven spare parts.
4. **Toxic Airfield** (26205, 26264, 26265). Get a replacement bot from Grindspark if needed. Wait close to five different geysers until each pool disappears. A second player should receive no credit from the first player's bot. Recover six possessions from Toxic Sludges and kill six Living Contaminations. Turn in all three quests to unlock 26316.
5. **Frostmane Hold** (26316, 26284, 26285, 26318, 26329). Open six cages, watch the prisoners escape and collect seven Stolen Powder Kegs. Both jobs unlock Finishin' the Job. Kill Bruggor and activate the detonator in either order. The kegs, tunnel impacts and boulder animation should fire once per activation. Check that the boulders reset. Return to Mekkatorque.
6. **Crushcog's Arsenal and Brewnall** (26331, 26333, 26339, 26342). Defeat eight minions, including both technicians and battle suits. Destroy five repaired tanks with grenades. Report to Jarvi and blind five sentry-bots with the Paintinator.
7. **Iceflow Lake** (26364). Start the assault through Mekkatorque's gossip. Try a second player during the speech. Check for one assault, four activated guardians and combat against Razlo. Aim the device first at empty ground, then at the boss. Check that allies can also finish unaided. Only a death should award defeat credit to nearby questers. Leave the area mid-event and retry after the actors reset. Check Jarvi's announcement and the temporary High Tinker on turn-in.
8. **Kharanos** (26373, optional 26380). Deliver Ciara's sample casks to Innkeeper Belm and report to Captain Tharran. Check that Frostmane Aggression (25724) is available at level 5.

| Class | The Future of Gnomeregan | Trainer | Meet the High Tinker |
| --- | ---: | --- | ---: |
| Warrior | 26203 | Drill Sergeant Steamcrank | 26425 |
| Hunter | 41217 | Muffinus Chromebrew | 41218 |
| Rogue | 26206 | Kelsey Steelspark | 26423 |
| Priest | 26199 | "Doc" Cogspin | 26422 |
| Mage | 26197 | Bipsi Frostflinger | 26421 |
| Warlock | 26202 | Alamar Grimm | 26424 |
| Monk | 31135 | Xi, Friend to the Small | 31137 |

## Reference and limitations

The route uses TDB, the supplied 7.3.5 spell and broadcast data, and WoWPro 7.3.5W's `01_05_Gylin_Gnome_Starter.lua`. The [decontamination description](https://warcraft.wiki.gg/wiki/Decontamination) and [Iceflow Lake event description](https://warcraft.wiki.gg/wiki/Down_with_Crushcog%21) informed the scene order. Vehicle heights, dialogue delays, combat cadence and reset delays are estimates. Check movement, sound, targeting visuals and timing in the client.
