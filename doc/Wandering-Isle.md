# The Wandering Isle in Legion 7.3.5

## Running the update

Build the server with Pandaria and spell scripts enabled. Back up the world database first, especially if you have custom spawns. Update `SourceDirectory` to the checkout and start the rebuilt worldserver with world updates enabled (`Updates.EnableDatabases = 15` by default, or `4` for world only). The [Monk changes](Monk-1-20.md) use world updates `2026_12_27_00` through `_03`. The island starts at `_04`. Apply the branch's updates in order.

Update `_04` replaces stock map 860 creature spawns in GUID ranges 450014–452374 and 456302–456308, and gameobjects in 300000–300908 and 302000–303012. It also places arrival NPCs on the mainland. Review local edits to those rows, templates, SmartAI and quest relations before merging. Use the extracted 7.3.5 maps, vmaps, mmaps and DB2s.

Run `mysql world < contrib/check_wandering_isle.sql` with the appropriate connection options. All queries should return no rows. They check quest links, objectives, class masks, prerequisites, turn-in markers, selected script bindings and dialogue recipients. Start a fresh neutral Pandaren with GM mode off for the gameplay tests. Existing characters with manually granted objectives can skip the phase changes the tests rely on.

## Coverage

TDB 735.00 with the fork's existing updates has 90 quest templates in area 5736. Before this work only 29784 (Ji) and 29782 (the pillar) had starters there. The route below covers 72 playable island quests, including seven alternatives for the first lesson. One character can complete 66, plus a faction marker and either one Alliance or two Horde quests. The [SQL check](../contrib/check_wandering_isle.sql) identifies every quest by title, ID and expected NPCs.

The route follows the supplied WoWPro 7.3.5W neutral guide (`01_12_Fluclo_Panda.lua`), QuestCompletist 109.7 pins, the client data and the quest objectives. Spawns, paths and scripts build on the [GPL WanderingIsle work in TrinityCore](https://github.com/Lopfest/TrinityCore/tree/3cfb73d76d286a27b3ce58bf2dd5f511d4356d93), adapted to this core and database.

| Stage | Quest IDs in a sample run | What to check in game |
| --- | --- | --- |
| Iron Bough | Monk 30027, Mage 30033, Hunter 30034, Priest 30035, Rogue 30036, Shaman 30037, Warrior 30038 | Shang Xi offers only the right lesson. Loot the class rack and equip the weapon or pair. |
| Training | 29406, 29524, 29408, 29409, 29410 | Strike five targets, spar with six trainees, burn the edict using the supplied flame and challenge Jaomin. |
| Aysa | 29424, 29419, 29414 | Recover the cargo and find the driver. Protect Aysa until the meditation bar fills. Check progress across a level gain. |
| Ji and Huo | 29522, 29417, 29523, 29418, 29420, 29664, 29421, 29422, 29423 | Use the Wind Stone at the shrine, gather fuel, light the braziers, duel Li Fei, offer the items and bring Huo to the temple. |
| Singing Pools | 29521, 29662, 29661, 29663, 29676 | Test the water transformations, pole jumps, monks, bell and reeds. Finish all three jobs before leaving. |
| Shu | 29677, 29666, 29678, 29679, 29680 | Use the pearl. Turn in Shu remotely, accept A New Friend from the follow-up window and step into the water spouts. Ride to the farm. |
| Dai-Lo Farmstead | 29769, 29770, 29768, 29771, 29772, 29774, 29775 | Recover the produce and mallet. Try finishing the gong and wood in either order. Ask Shu to wake Wugou and ride the cart back. |
| Morning Breeze | 29776, 29778, 29783, 29777, 29781, 29780, 29779, 29782, 29784 | Clean the scrolls, bring stone and brushes, gather fireworks and defeat the hozen and Ruk-Ruk. Take Stronger Than Bone from the pillar. [Balanced Perspective](https://warcraft.wiki.gg/wiki/Balanced_Perspective) follows all four jobs. |
| Dafeng and Zhao-Ren | 29785, 29786 | Move between shelters during the pauses in the wind. Fire nearby launchers as the serpent passes, then attack when it lands. |
| Elders' Path | 29787, 29788, 29789, 29790, 29791, 29792 | Finish the guardian encounter, charms and scamps. Watch Shang Xi's farewell, board the balloon and check the landing. |
| Pei-Wu Forest | 30591, 29795, 30589, 30590, 29793, 29796 | Finish both forest jobs, follow Ji and collect explosives while clearing the shore. |
| The wreck | 29794, 29797, 29665, 29798, 30767 | Carry three sailors back separately, recover supplies and clear tormentors. Fight Vordraka and follow Aysa onto the ship. |
| Healing and departure | 29799, 29800, 31450 | Free healers, defend them and check the healer count and progress bar. Return by cart. Speak with Shang Xi's spirit to choose a faction. |
| [Alliance](https://warcraft.wiki.gg/wiki/Joining_the_Alliance) | 30987 | Turn in 31450 outside Stormwind. Walk with Aysa and Jojo through the city to Anduin. Pause at groups of residents for dialogue. |
| [Horde](https://warcraft.wiki.gg/wiki/Joining_the_Horde) | 31012, 31013 | Turn in 31450 outside Orgrimmar. Walk with Ji to Garrosh and follow the conversation in the hold. |

## Recovery and presentation checks

- On Morning Breeze Village (29776), ride Shang Xi's wind to the top of the temple. Return to him before handing in the quest. Ask for another lift and follow Ji across the bridges. After handing in the quest, the Uplifting Draft at the temple provides the return trip until the balloon journey.
- Check the quest map after completing objectives. Shang Xi, Wei, Ji and Garrosh should be close to their turn-in markers. From Bad to Worse should point to Jojo at the wreck. The old extra marker at the forest camp had no quest giver.
- Bring Huo past Chia-hui and the brewers on the way to the temple. Check that Chia-hui notices Huo and Brewer Lin congratulates you. After Mandori Gate, listen for Korga and Wei at the camp. Try both passages with a pet or another player nearby.
- Try two players in the same phase. Check the companion, escort and balloon for each player. Abandon and retake an escort, dismount early, and reconnect before and after flight credit.
- Use separate characters for the two permanent choices. Check language, race, home bind, the departure movie, arrival, companion recovery after login and cleanup on hand-in.
- The server tests exercise map updates, objective and reward processing, interactions, movement, phase and packet state, and saved character rows. They simulate the client, movement between sites, combat damage and some reconnects. Check visuals, voice, pacing, difficulty and uninterrupted travel in the graphical client. Five missing Stormwind speakers use estimated positions on the route.

## Other area records

The remaining 18 templates include the two automatic faction markers (30454 and 30455). [Much to Learn](https://warcraft.wiki.gg/wiki/Much_to_Learn) (29404 and 30039–30045), 29405, 29407, [Barrel of Monkies](https://warcraft.wiki.gg/wiki/Barrel_of_Monkies) (29703) and 29773 are outside the [playable route](https://warcraft.wiki.gg/wiki/Wandering_Isle_storyline). The finale uses 29799 and 31450 in place of 30817 and 30818. The internal binding quest 32396 and level 98 class hall quest 40236 stay outside the starting chain.
