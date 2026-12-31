# Jade Forest introductions for 7.3.5

These routes start in Stormwind and Orgrimmar and end when you turn in **In Search of Wisdom** (29922) or **Dawn's Blossom** (30015) to Lorewalker Cho. The shared quest line beyond that meeting is outside this update.

## Before the first run

1. Back up your databases. If you have custom Jade Forest spawns or scripts, review the [world updates](../sql/updates/world/master) from `2026_12_31_00_world.sql` through `2026_12_31_62_world.sql` before applying them.
2. Rebuild worldserver with the Pandaria scripts enabled. Set `SourceDirectory` to this checkout and use the 7.3.5 maps and collision data. The capital ships, landings and scoped encounters use terrain from more than one map. Leave `vmap.enableHeight` and `vmap.enableLOS` enabled. If your data directory includes the matching movement maps, enable `mmap.enablePathFinding` as well.
3. Run `python3 contrib/check_legion_data.py --jade-forest /path/to/DataDir` to check the terrain and ship collision files. The [file check](../contrib/check_legion_data.py) accepts the Stygian Scar model from the game object index or the extracted `vmaps/Orc_Ship_01.wmo.vmo` fallback.
4. Start worldserver with world updates enabled. Run [the read-only checks](../contrib/check_jade_forest_intro.sql) against the world database. Each result set should be empty.

## Getting to Pandaria

Use a fresh level 80 character of each faction, turn GM mode off and leave bag space for quest items. At level 80, **Wars on Two Fronts** puts Special Duty Assignments in your bags. Use the papers and choose Pandaria. The capital, command board and Adventure Guide offers are alternate introductions. A character following one should not need the others.

* **Alliance** — Enter the war room in Stormwind Keep, watch the briefing and speak to Rell Nightwind. Accept **The Mission** and fly to Sky Admiral Rogers on the *Skyfire*.
* **Horde** — Enter Grommash Hold in Orgrimmar and speak to General Nazgrim. Take **All Aboard!**, fly to *Hellscream's Fist* and accept **Into the Mists**.

Talk to the commander on deck to begin the crossing. For a recovery test, disconnect during the arrival scene or leave the gun early. Return to the ship and check that you can continue with the same objective counts.

## Alliance

| Chapter and final quest ID | What to check |
| --- | --- |
| Paw'don Village (31745) | Use the gyrocopter to clear the soldiers and shredders, then destroy both ships. Parachute down, use the flare and enter Paw'don. Rescue the pilots and follow the orchard story. Turn in all four assignments at Twinspire Keep before fighting Ga'trul. Take the flight back. |
| Spirits of the Water (29894) | Search the wreck of the *Vanguard*, free Admiral Taylor and his crew at the Slingtail Pits and follow them to Pearlfin. Complete both **The Pearlfin Situation** and **Road Rations**. Recover the heirlooms and instruments, then ask Elder Lusshan to start the ceremony. |
| Pearlfin Village (29905 and 29906) | Hear the four SI:7 reports. Train the Pearlfin, take the fight to the hozen and confront Chief Gukgut. Check the training and Lorewalker leads after **Take No Prisoners**. |
| The White Pawn (29901) | Find Cho's brew, visit the garden and collect all three ingredients. Meditate at the pagoda, follow Anduin to the Den of Sorrow and help the spirits. Watch **Anduin's Decision**, then take **In Search of Wisdom** from Elder Lusshan. |

At Pearlfin, check **The Waterspeaking Ceremony** in the achievement panel after **Spirits of the Water**. **Pearlfin Village** needs both **Let Them Burn** and **Carp Diem**.

## Horde

| Chapter and final quest ID | What to check |
| --- | --- |
| The Remains of Hellscream's Fist (29694) | Aim the deck cannon at both troops and guns, then survive the crash. Break the barricades, find Dubs on the roof and watch Doren escape. Reach Honeydew and turn in **Regroup!** |
| First Contact (31779) | Help Zin'Jun recover his belongings and confront Konk. Finish the four assignments at Strongarm Airstrip, fight Doren and raise the Horde banner. Pick up **Nazgrim's Command** at the flag. |
| Strange Bedfellows (29879) | Investigate the wreckage, use both weapons in **Acid Rain** and follow Cho through his stories and the family vision. Rescue the hozen at the lake. |
| Grookin Hill (29967) | Supply and arm the hozen, listen to the four scouting reports and help Rivett fend off the jinyu with methane grenades. Destroy the Alliance camp at the Scenic Overlook before asking Nazgrim for **Dawn's Blossom**. |

## Dawn's Blossom

Use Ut-Nam at Pearlfin or the Grookin Flapmaster. This flight should work with an empty purse. On the Alliance flight, look for the intact jade serpent at the Serpent's Heart. The [battle that destroys it](https://warcraft.wiki.gg/wiki/Last_Piece_of_the_Puzzle) comes later. On arrival, approach Cho near the flight master. The cubs should follow you. Hand the quest to Cho, check that the cubs leave, and watch Cho's conversation and departure. Stop here. You should have the four chapters for your faction without receiving credit for later chapters.

## Recovery checks

* During the landing, sign out before the cinematic ends. After reconnecting, check for the correct ship or wreck, your quest giver and the next objective.
* On Alliance, leave the waterspeaking ceremony early, then start it again with Lusshan. Reuse one pool in the Den of Sorrow and check that only a different pool advances **Sacred Waters**.
* After feeding the birds in **A Visit with Lorewalker Cho**, turn in the quest and collect all three ingredient quests from Cho beside the birds. On a second run, sign out or follow the map marker to the table. Cho should let you finish there and offer any remaining ingredients.
* Follow Cho up the slope to the pagoda. Check that he clears the pillars and the candles. Let the meditation bar reach an extreme. Wait for Cho to wake you, then use the brew again. This time keep the bar near the middle and leave room for the final gong.
* On Horde, leave **Acid Rain** partway through. Board again and finish the remaining counters. At Rivett's station, exit once, then talk to him again and repel the jinyu.
* Exit an SI:7 or scouting report early. Talk to the storyteller in the village to retry. On the last report, walk to the rifle and right-click the guards. Give the escort time to move away from the barrels before shooting them. If the escort falls, the report should remain incomplete.
* Have two characters start the last report together. Wait at least five seconds, then use the rifle at the same time. Both players should enter the scope and see their own escort. Exit on one character and finish on the other.
* After **Bigger Fish to Fry**, check that each member of the Pearlfin strike team takes up a separate position. At the Overlook, ride far enough ahead of Nazgrim to lose sight of him, then dismount within the quest area. He should catch up and still offer his quests.

## Test coverage

Server tests followed both routes, checked all eight chapter criteria and stopped at the handoffs. Recovery runs saved and reloaded characters at 17 points across the two routes. The tests covered both settings of `mmap.enablePathFinding`. Separate runs exercised the alternate starts, two players on the gunships and two players using the same rifle.

Client checks used build 26972 under Wine and reached Cho with each faction. They included GM travel, damage, items and saved checkpoints. For a normal playthrough, pay particular attention to combat difficulty, travel time and the effects of quest rewards on inventory space.

One uphill Charge from Chief Gukgut's pit dropped the character through the ground with pathfinding disabled. It did not recur on retest. If it happens, record both positions and the pathfinding setting.

## Reference data and limits

The [database check](../contrib/check_jade_forest_intro.sql) covers 115 quest records, including alternate starts, optional objectives and mutually exclusive versions. A single character does not take all 115.

Two visual details have known limits. The *Bladefist Reaper* is part of the map. The two ships explode and award credit when you destroy the powder, but their hulls stay in place. During Cho's family vision, build 26972 has seven sets of ancestors. Allied races see the human figures without the Forsaken narration.

* Quest text, objectives and numbered dialogue come from TDB 735.00, the 7.3.5 client tables and the supplied hotfix data. The achievement checkpoints above use `CriteriaTree` and `Criteria` from build 26972.
* The supplied QuestCompletist data, the 2018 WoW-Pro routes for [Alliance](https://github.com/Ludovicus-Maior/WoW-Pro-Guides/blob/1581b21cb21cd3fe68314d9a42aa8b7e1720a34e/WoWPro_Leveling/Alliance/85_86_Rajitazi_JadeForest.lua) and [Horde](https://github.com/Ludovicus-Maior/WoW-Pro-Guides/blob/58ee5c1e8fbd6fdad8ed31b1105065f72b1272a5/WoWPro_Leveling/Horde/85_86_Emmaleah_JadeForest.lua), and the [Jade Forest storyline](https://warcraft.wiki.gg/wiki/Jade_Forest_storyline) helped establish order, branch points and locations. The client and TDB take precedence where expansions differ.
* The [5.4.8 world data](https://github.com/alexkulya/pandaria_5.4.8/tree/e6b18fd20cc7e7f5917c96f12f11119cc74639aa/sql/base) and [7.3.5 world data](https://github.com/dufernst/LegionCore-7.3.5/tree/9222216e0dda0708ae53e6e6f6b07db7d65ba46f/sql/base) provided additional placement references. Check reconstructed movement, wave timing, dialogue timing and combat difficulty against any available 7.3.5 recordings.
