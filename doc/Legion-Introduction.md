# Alliance introduction to Legion on 7.3.5

**Client build 26972.** Start with a level 98 or higher Alliance character who has never done the introduction. Use a class other than Demon Hunter and turn GM mode off before logging in. Leave PvP off to check ordinary attacks and healing. Reaching 98 in the world also starts the quest. Leave a few bag slots free.

The first six quests lead directly to **In the Blink of an Eye**. After its turn-in, Archivist Elysiana offers the six pre-launch quests in two chapters. This follows the [Legion introduction route](https://www.wow-pro.com/legion-intro-guide-alliance/) and the [Archivist's catch-up options](https://warcraft.wiki.gg/wiki/Archivist_Elysiana). The scenario here is the Alliance assault. The Horde fights on the other bank and the ridge.

## Installation

1. Back up the databases, rebuild worldserver with the Legion scripts, and point `SourceDirectory` at the updated checkout. Apply the world **and** hotfixes updates together. The default `Updates.EnableDatabases = 15` includes both. The world updates begin at `2026_12_30_00_world.sql`. The hotfixes update supplies the letter and neutralization crystal.
2. Run `python3 contrib/check_legion_data.py /path/to/DataDir`. The [file check](../contrib/check_legion_data.py) reads the terrain and collision headers. Leave `vmap.enableHeight = 1` and `vmap.enableLOS = 1`. The landings, ship decks, ice bridges and Dalaran over Karazhan depend on collision models. Older extractions can be missing the ice bridge, `vmaps/File001609C3.xxx.vmo` (file data ID 1444291).
3. If the VMAP set is incomplete, build the current tools with `-DTOOLS=1`. Run the commands below in an empty working directory with the tools on your path. The client path contains `Data` and `.build.info`. With worldserver stopped, keep the old VMAP set as a backup and install the new `vmaps` directory under `DataDir`.
4. After starting worldserver and letting the updater finish, run the [world checks](../contrib/check_legion_intro.sql) and [hotfixes checks](../contrib/check_legion_intro_hotfixes.sql) against their respective databases. Each result should be empty.

```sh
vmap4extractor -d /path/to/client
mkdir -p vmaps
vmap4assembler Buildings vmaps
```

## Stormwind to the Broken Isles

| Quest | What to check |
| --- | --- |
| The Legion Returns (40519) | Use the Stormwind Portal Stone in the quest tracker. Meet Recruiter Lee at Stormwind Harbor. For a full playthrough, decline the optional skip if offered. |
| To Be Prepared (42782) | Polish armor at a keg, empower a weapon at the crystals, eat a meal and win a training duel. Turn in to Knight Dameron. |
| The Battle for Broken Shore (42740) | Check the north pier for the expedition ship. A character outside this phase should still see the regular Northrend ferry when it docks. Speak to Captain Angelica, complete all nine stages below and find Genn on the returning gunship. |
| The Fallen Lion (40517) | Take the optional gryphon or travel to Stormwind Keep. Hear the mourners, deliver Varian's letter to Anduin and stay for his reply. Wait for Jace to approach. |
| Demons Among Us (40593) | Speak to Jace, kill five infiltrators and destroy both portals. Check the courtyard and the Petitioner's Chamber separately. Return to Anduin. |
| Illidari Allies (44120) | Find Elerion Bladedancer in the Mage Quarter. Turning in should start quest 44663. |
| In the Blink of an Eye (44663) | Use the portal in Stormwind Keep. Speak to Khadgar in Dalaran above Deadwind Pass, watch the relocation and turn in to Emissary Auldbridge in the Broken Isles. Verify the Dalaran Hearthstone. |

### The Battle for Broken Shore

The first arrival opens a 20-second boarding window for up to 20 Alliance players on the same worldserver. The ship reserves seats for the rest of a boarding party. Test once alone, then board together and have one player skip a scene while the other watches. Both should advance. Use **Release Spirit** after a death to check the current rally point.

| Stage | Expected progression |
| --- | --- |
| 1. The Broken Shore | Walk around the deck during the crossing. The landing movie should leave you on top of the wreck, facing the beach. |
| 2. Storm The Beach | Attack a Felstalker Dreadhound without enabling PvP. Kill 33 demons and all three Fel Lords. Destroy all three crystals on each of the three spires. Try a different order on a second run. |
| 3. Defeat the Commander | Arganoth lands and becomes attackable. Check his ground attack and infernals, then defeat him. |
| 4. Find Varian | Follow Genn and Jaina up the hill. After the overlook scene, go down through the bombardment to Varian. |
| 5. Destroy the Portal | Fight the reinforcements and destroy the four anchors guarding the gateway. |
| 6. Raze the Black City | Follow the group to the scouts. Mix demon kills, prisoner rescues and siege objectives. Check that the bar advances in different amounts and completes at 300 points. |
| 7. The Highlord | Regroup after the city scene, cross Jaina's ice bridge and approach Tirion. Wait for the confrontation. |
| 8. Krosus | Expect bank changes at 75%, 50% and 25%. Fight the smaller demons on your bank while he faces the Horde. |
| 9. Stop Gul'dan | Cross the second bridge, reach the ridge, and fight both waves near the Tomb. Avoid the portal itself. Watch the reinforcements arrive and the extraction movie play. |

## Archivist Elysiana

Find Elysiana in the Violet Citadel in Broken Isles Dalaran after turning in 44663. Choose the Council chapter and accept the quest she offers. Use the Stormwind portal in the Greyfang Enclave and then the portal in Stormwind Keep to reach the earlier Dalaran. Return to Elysiana between chapters. If you abandon a chapter quest, she offers the first missing quest. Completed chapters disappear from her menu.

| Chapter | Quest | What to check |
| --- | --- | --- |
| Council | Calling of the Council (40717) | Follow Khadgar around the terrace and through the Violet Citadel entrance. Speak to him again and stay for the Council vote. |
| Council | The Diamond King (42970) | Wait for Brann, tell him you are ready and use the pad. Finish the eight stages in Ulduar and take the portal to Khadgar outside Karazhan. |
| Council | Hiding in the Stacks (40755) | Open the portcullis and enter Karazhan. Finish the eleven stages below, take the portal back to Dalaran and turn in to Modera. Expect to return to Elysiana. |
| Siege | City Under Siege (44182) | Return to the besieged Dalaran above Karazhan and find Khadgar at the Chamber of the Guardian. |
| Siege | Anomalous Anomalies (44421) | Use the quest crystal on four large Unstable Anomalies. The smaller orbs should give no credit. |
| Siege | Author! Author! (44500) | When Khadgar's menu opens after the previous turn-in, wait a few seconds and choose **Begin the summoning**. One click should start the ritual. Stay for Alodi's message and turn in to Khadgar. Verify the return to Elysiana without a second relocation reward. |

Both Ulduar and Karazhan use solo scenarios. In a separate test, enter Karazhan without the archive quest to verify the ordinary raid destination.

### Ulduar

| Stage | Expected progression |
| --- | --- |
| 1. Follow the Caretaker | Meet Brann and Khadgar and follow G33-WH12 through the Antechamber. |
| 2. Remove the Infestation | Defeat both Faceless Echoes. |
| 3. Locate Magni | Approach the fel barrier with the expedition. |
| 4. Bring Down the Barrier | Signal Khadgar to dispel it. |
| 5. Defeat the Demons | Defeat Inquisitor Ha'zaduum and both guards. Watch for the eye beam. |
| 6. Escort Magni | Walk with Magni to the Celestial Planetarium. |
| 7. Enter the Planetarium | Ask Magni to open the doors. Wait for the doors to finish opening and follow him down the ramp. |
| 8. The Diamond King's Message | Stay for the projection and Magni's message. Use the portal to Karazhan. |

### Karazhan

| Stage | Expected progression |
| --- | --- |
| 1. The Archmage | Follow Khadgar to the stairs and tell him to begin. |
| 2. Visions of the Past | Follow the visions up the stairs and stay near Khadgar for the warning. |
| 3. Medivh's Defenses | Disable the Arcane Protector. |
| 4. We Are Not Alone | Return to the stairs with Khadgar. Check that the advancing demons stop at his barrier. |
| 5. Breaking In | Khadgar takes the left mark. Use the glowing mark on the right. Interrupt the eight-second channel once, then retry. The ward should disappear only after a full channel. |
| 6. Wisped Away | Follow Khadgar upstairs. Read the Guardian's Arcanum and fly through the Opera Hall to the library. |
| 7. Bookkeeping | Destroy six Agitated Tomes. |
| 8. Not the Intruders You're Looking For | Weaken all three guardians until they shut down. |
| 9. Defenders of Karazhan | Reactivate each guardian. Check that they move to defend the entrance. |
| 10. Knowledge is Key | Follow the orb. Open the marked book and close the loot window once. Check that the objective waits until you take the volume. |
| 11. Words of the Wise | Listen to Khadgar's instructions. Use the portal to Dalaran and keep the book until turn-in. |

### Optional skip and interruption tests

* On an eligible second character, speak to Lee before accepting **To Be Prepared**. The skip uses 44184, the other version of **In the Blink of an Eye**. Check the arrival reward and Elysiana's offer to catch up on the missed assault.
* Release spirit near Elysiana in Broken Isles Dalaran, then try again in Dalaran above Karazhan during **City Under Siege**. Each ghost should appear at Antonidas Memorial with a working spirit healer in the same city. On the ground in Deadwind Pass the graveyard should still be Morgan's Plot.
* Log out on the voyage, after landing, and during the last movie. Rejoin a live party after the ship has disappeared. If the instance expires, an unfinished character should return to the captain and a successful one to the gunship. Check that a fresh run has all its enemies.
* Before a solo scenario is complete, let the empty instance unload. Expect to return to the Ulduar pad or the front of Karazhan. New instances count towards `AccountInstancesPerHour` (default 5).
* Interrupt the audience, council vote, relocation and Alodi ritual. Check that an unfinished scene can be started again and grants its objective only once.
* Check the transitions after hearing Magni's message and after looting the library tome. An interruption should preserve the earned objective or item.

## Evidence and limits

The 7.3.5 world database supplies the quest objectives and links. The supplied QuestCompletist 109.7 list confirms the level and names for most of the route. It only lists the Horde Council quest (40718), so use the [Alliance quest](https://warcraft.wiki.gg/wiki/Calling_of_the_Council) from the world database (40717). The client tables provide the scenario order, criteria, spells, broadcast text, scene packages, movies and transport paths. For placement and timing, the implementation also uses the [LegionCore data](https://github.com/dufernst/LegionCore-7.3.5/tree/9222216e0dda0708ae53e6e6f6b07db7d65ba46f/sql/base), [AshamaneCore's Legion updates](https://github.com/AshamaneProject/AshamaneCore/tree/b3ec0305caba2ab84596da501e9213ec4707d026/sql/ashamane/old/world) and the [Alliance scenario walkthrough](https://warcraft.wiki.gg/wiki/The_Battle_for_Broken_Shore_%28Alliance%29).

The client files do not contain Blizzard's server scripts. Some spawn positions, march formations, timings, combat scaling and the two missing quest item records were reconstructed. The boarding window groups players on one worldserver.

An assisted playthrough on build 26972 completed all 13 quests with a level 98 Alliance mage. It used GM commands for movement, damage and survival. A dwarf paladin tested Lee's skip, Elysiana's offer to revisit the assault and both Dalaran graveyards. Individual chapters were replayed as fixes landed. Server tests also ran the assault with 20 simulated players and checked that a 21st entered a separate instance. An unassisted run and a group of real clients are still needed to assess combat difficulty, scene synchronization and movement under normal play.
