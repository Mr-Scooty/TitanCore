# Death Knight starting campaign in Legion 7.3.5

## Setup

Back up the world database and rebuild with Eastern Kingdoms and spell scripts enabled. Point `SourceDirectory` to this checkout and start worldserver with updates enabled for the world database. Use the extracted 7.3.5 client data. Apply the branch's updates in order. The [class changes](Death-Knight-55-60.md) start at `2026_12_27_12_world.sql` and the campaign starts at `2026_12_27_17_world.sql`. Review changes to local spawns on maps 609, 0 and 1, particularly creature GUIDs 460001–460003.

Run `mysql world < contrib/check_death_knight_start.sql` and `mysql world < contrib/check_starter_spells.sql` with the appropriate connection options. Each query should return no rows. The [quest check](../contrib/check_death_knight_start.sql) lists each quest, its giver, destination, prerequisites and targets. The [class check](../contrib/check_starter_spells.sql) covers both starter classes. Use a fresh level 55 Death Knight with GM mode off. Try at least one character from each faction. Switch to Frost before the first weapon reward to check the dual-wield route.

## Coverage

The 7.3.5 TDB has 61 quests in the Death Knight category. Two are disabled legacy records (12625 and 12626). The Ebon Hold area also has the disabled introduction 12781. The 59 active IDs include twelve versions of A Special Surprise, two capital endings and the optional repeatable brew. A character can do 47 distinct quests counting the repeatable once.

The route follows the supplied WoWPro 7.3.5W guide (`55_58_Jame_Scarlet_Enclave.lua`), client spell records, broadcast text, map data and TDB objectives. Quest chains use the server's previous quest, exclusive group and condition checks. A follow-up displayed by the client alone cannot enforce those requirements.

| Stage | Quest IDs | Existing behavior and repairs to check |
| --- | --- | --- |
| Ebon Hold | 12593, 12619, 12842, 12848 | Follow the existing introduction. The forge channel should consume the worn sword once and give you a runeblade. Equip a reward, learn Runeforging and apply Razorice by the forge for credit. Duplicate forge objects and early completion have been removed. Use the key to free an initiate, wait until the initiate attacks and kill them. |
| The Eye | 12636, 12641, 12657 | Check possession, automatic flight, Shroud, analysis at all four locations and Recall. The Eye used to see only the survey targets. It should now see New Avalon's defenders and townsfolk. Fly low and use Summon Ghouls on visible ground beside a Crusader. Check that the ghouls draw fire. Take the teleporter down to Darion. |
| Command and departure | 12850, 12849, 12670 | Visit Lord Thorval for the optional explanation of the three schools. Report to Thalanor and use the gryphon to reach Prince Valanar. Check both teleporters and both gryphon directions. |
| Havenshire | 12678, 12679, 12711, 12733 | Kill ten Crusaders or peasants and ten citizens, gather fifteen arrows and read the optional mail. The mailbox and arrows belong to the first phase. Olrun should appear and offer five duels. Try initiates, a pet’s winning blow, a lost duel and a duel against another Death Knight. |
| Horses | 12680, 12687, 12697 | Test a stallion, mare or colt. Only delivery to Salanar should count. Enter the shadows, defeat a rider, mount the freed charger and return it. Check the exit from the shadow phase, riding and the mount reward. Valanar offers the next quest after 12678, 12679, 12733 and 12687. |
| The mine | 12698, 12700 | Use the harvester on miners. Fight ghosts and bring five transformed ghouls to Gothik. Each follower should count once, run to the pit and disappear. |
| Light's Point | 12701, 12706, 12714 | Use the mine car, dismount at a ship and man a cannon. Check reinforcements, anti-personnel fire, the hundredth kill and the escape gryphon. Try the other ship on a separate run. Fly up to report victory and back down for the next phase. |
| New Avalon | 12715, 12716, 12719, 12722, 12717, 12718 | Collect the cauldron supplies, skulls and registry. Kill the mayor, ten soldiers and fifteen citizens. The ingredients and cauldron now appear in the correct chapter. Use the cauldron for Noth's optional brew and again with twenty more skulls. |
| Persuasion | 12720, 12723 | Open the box. Frost receives two one-handed weapons. Blood and Unholy receive one two-hander. Equip them and melee eligible Crusaders until one talks. The witness must finish the confession. Return to Keleseth after 12716, 12720 and 12722. |
| Scarlet Hold | 12724, 12725, 12727, 12738 | Recover the patrol schedule upstairs and find Koltira below. His defense now starts on acceptance. Stand in his Anti-Magic Zone, survive three waves and kill Valroth. Loot the remains and wait for Koltira's escape. Also test leaving and returning. |
| The chapel | 12739, 12742–12750, 28649, 28650, then 12751 | Only the corresponding prisoner quest in the table below should appear. Approach, listen, wait for the prisoner to kneel and kill them. Walking away during the speech should reset it. The Legion broadcasts now include Goblin and Worgen dialogue and a missing Blood Elf line. |
| The overlook | 12754, 12755, 12756, 12757 | Turn in both 12724 and 12751. Use the cover at Scarlet Overlook. The courier should approach your own tree. Loot the two items, meet Abbendis in disguise and take Orbaz's portal back to Darion. |
| Frostbrood | 12778, 12779, 12800 | Report to the Lich King below. Use the horn, fly, devour Crusaders and keep moving to dodge projectiles. Frozen Deathbolt has separate damage ranges for soldiers and ballistas. Verify 150 soldiers and ten ballistas. Turn in and find Thalanor at Browman Mill. |
| Light's Hope | 12801 | Tell Darion you are ready, watch the countdown, join the charge and stay near the chapel through the confrontation. Movement effects in the scene used to interrupt the script before the Ashbringer exchange and credit. Turn in to Darion and check the Death Gate unlock. |
| Ebon Hold | 13165, 13166 | Cast Death Gate and click it. Check the new phase, ride the teleporter up, lure Patchwerk to the living knights and finish both objectives. The four defenders can now assist. Use the return pad. |
| Alliance | 13188 | Take Tirion's letter and the Stormwind portal. Check the guards, citizens and Anduin in the keep. The old Varian hand-in and the missing portal destination are corrected. |
| Horde | 13189 | Take the Orgrimmar portal and approach Saurfang inside Grommash Hold. The old Vol'jin hand-in has been removed. Saurfang should remain visible through his speech. Leave and re-enter the room. |

| Alliance | Prisoner quest | Horde | Prisoner quest |
| --- | --- | --- | --- |
| Human | 12742 | Orc | 12748 |
| Dwarf | 12744 | Undead | 12750 |
| Night Elf | 12743 | Tauren | 12739 |
| Gnome | 12745 | Troll | 12749 |
| Draenei | 12746 | Blood Elf | 12747 |
| Worgen | 28649 | Goblin | 28650 |

## The ending

Check the map after the battle scene. The turn-in marker should be beside Darion at the chapel. Later, the hand-in marker for Tirion's letter should point to Anduin or Saurfang in the appropriate city.

[The Light of Dawn](https://warcraft.wiki.gg/wiki/The_Light_of_Dawn_%28quest%29) is a shared outdoor event. The player fights at Light's Hope. Darion, Tirion and the Lich King then confront each other. Check the army counters, Might of Mograine, the visions, the Ashbringer exchange and the Lich King's departure. Stay alive and within 50 yards of Darion for the final credit. A second player should be able to join without restarting the countdown.

Equip the gear earned in the earlier chapters. Follow Darion during the charge and watch the five Argent champions engage him and his commanders. Attack a nearby Defender of the Light. The champions used to rush the first player into melee together. They can still retaliate when attacked. Check health regeneration inside the buff and try a second battle after the reset.

[Taking Back Acherus](https://warcraft.wiki.gg/wiki/Taking_Back_Acherus) leads to [the fight for the hold](https://warcraft.wiki.gg/wiki/The_Battle_For_The_Ebon_Hold). After [Anduin](https://warcraft.wiki.gg/wiki/Where_Kings_Walk) or [Saurfang](https://warcraft.wiki.gg/wiki/Quest%3ASaurfang%27s_Blessing) accepts the letter, verify that pacification, silence and the hostile reception end. The character is free of the Lich King and remains a Death Knight with Runeforging, the mount and Death Gate. Test the gate again from outside the hold.

## Recovery tests

- Unlock a Soul Prison with the key from quest 12848. Leave before the initiate picks up a weapon and return to the same cell. The initiate should kneel again and the lock should accept the same key.
- During [Death Comes From On High](https://warcraft.wiki.gg/wiki/Death_Comes_From_On_High), scan a building and let a Crusader destroy the Eye. Check that you can see the control mechanism again. Launch another Eye and finish the remaining scans. Try reconnecting while controlling the Eye. [Summon Ghouls](https://www.wowhead.com/spell=51904/summon-ghouls-on-scarlet-crusade) has its own twenty-second cooldown and shares a five-second cooldown with Recall.
- Reconnect with 12715, 12801, 13165, 13166 and either 13188 or 13189 in your log, one at a time. Check the current chapter, equipped weapon, runeforge enchantment, quest objectives and spell access.
- Have two knights take Death's Challenge. Check the victory announcement and a single point of progress for the winner after a knockout or surrender. Cancel a challenge before it starts or leave the duel area during a fight. Neither should grant credit.
- After Noth's Special Brew (12717), open More Skulls For Brew (12718) at the cauldron (190936) with zero or 19 skulls (39328). The quest should stay available without offering a reward. Start again with 20 and remove one before requesting the reward. Repeat with the removal just before confirming the reward. Both attempts should return to the item prompt and leave the remaining skulls untouched.
- Restore the twentieth skull and turn in all 20 for five brews (39327). With 40 skulls and room for ten brews, complete two more exchanges. Each should consume exactly 20 skulls. At the 20-brew carry limit, check that the cauldron takes no skulls and lets you retry after making room.
- During Bloody Breakout (12727), stay near Koltira after the three acolyte waves. Let Valroth evade and despawn. Koltira should keep his Anti-Magic Zone up and summon one replacement without repeating the waves or announcing victory. Check the same recovery after a failed summon or a death without player credit.
- Kill the replacement yourself or let your ghoul land the killing blow. Expect one set of remains and one escape sequence, even if the corpse disappears immediately. Loot Valroth's Head (39510), turn it in to Thassarian and accept A Cry For Vengeance! (12738).
- On a separate run, abandon Bloody Breakout before the replacement appears. Koltira should despawn without summoning another Valroth. Once Koltira returns, accept the quest again and check that the defense starts from the first wave.
- Check the [Scourgestone](https://warcraft.wiki.gg/wiki/Bind_point) in a new character's bags. It should return you to the original Ebon Hold with an hour's cooldown. The Light of Dawn changes the bind to the liberated hold. The stone should stop working and disappear when you leave the starter map.
- Die in the Scarlet Enclave. Undying Resolve should summon a Val'kyr visible to the fallen knight. Accept the resurrection and die again within ten minutes. The second death should use ordinary graveyard recovery.
- Use Death Gate after completing The Light of Dawn without taking 13165. Darion in Acherus should offer it. Abandon it inside the hold and try again.
- If you abandon the letter, [leave the capital and its surrounding region](https://www.wowhead.com/forums/topic/stuck-in-stormwin-dk-291460) (Elwynn Forest or Durotar). The silence should lift. Cast Death Gate to return to Darion, take the quest again and use the portal. Check that the reception resumes and ends on turn-in. Reconnect and verify the character's class, specialization, skills and location.

## Implementation choices and client checks

- The prisoners and practice opponents share Icy Touch, Blood Strike, Plague Strike and Death Coil. Their creature templates have no runes or Runic Power. Their scripts skip those costs while keeping spell range and targeting. The [older Death Coil handler](https://github.com/TrinityCore/TrinityCore/blob/3.3.5/src/server/scripts/Spells/spell_dk.cpp) also used the damage spell 47632 for 52375. I used the 7.3.5 tooltip's 40% base damage with that spell's attack power scaling. Check the hit size and the pacing of a duel. A lethal practice hit should leave the player at one health, end the duel and remove the initiate's effects.
- The battle uses the client's world states and the TDB waypoints. It has a five-minute countdown, a limit of 100 fallen defenders or five minutes of combat, and a three-minute hand-in window before the actors return to the mill. A smaller group of reinforcements represents the two armies. Holy Wrath can hit a player directly. Its escalating chain jumps are restricted to creatures after late jumps killed fully buffed characters in one hit.
- The Goblin and Worgen prisoners use estimated positions in the chapel. Saurfang uses the template already linked to the Legion quest and a quest-specific phase in the hold. The Stormwind portal uses the coordinates from the [AzerothCore target positions](https://github.com/azerothcore/azerothcore-wotlk/blob/master/data/sql/base/db_world/spell_target_position.sql), checked against the supplied terrain. The updated English reward text does not replace separately translated text.
- [An End to All Things](https://warcraft.wiki.gg/wiki/An_End_To_All_Things...) expects active dodging. Circle above a ballista while shooting. Dive close to a soldier to feed and keep moving while the dragon recovers.
- Server tests use simulated player sessions, the actual world database and the server's quest, inventory, vehicle, spell and AI systems. They control travel between sites, some damage, health and cooldowns. Check dialogue timing, visuals, movement, flight controls, combat difficulty, disconnects and crowded events with the graphical client.
