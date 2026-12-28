# Kezan on Legion 7.3.5

The route starts with Sassy Hardwrench and ends on the Lost Isles beach. It uses 28 quest records. Each goblin follows 24 of them, with three pairs of character-specific quests and two ways to accept Fourth and Goal. The other Kezan records include tracking quests, retired content and replacement keys. The shared map also contains the Lost Isles campaign.

The route follows the supplied 7.3.5 WoWPro Kezan guide, the 2018 world database and the client spell, vehicle and item data. The phase boundaries, vehicle routes, encounter timing and short prompts were reconstructed from these sources. Exact retail pathing, camera work and dialogue timing need client testing.

## Installation and checks

Build worldserver and apply world updates `2026_12_28_21` through `2026_12_28_26` together. The usual world database updater can apply these on startup. Run `contrib/check_kezan.sql` against the updated world database. Each query should return zero rows. The checks cover the quest graph, objectives, key spawns, vehicles and phase rules.

Use a new goblin without GM mode for each route. The numbers in parentheses are quest IDs. A second player on the same quest helps test credit isolation.

## In-game route

1. Take **Taking Care of Business** (14138). Pick up both **Trouble in the Mines** (14075) and **Good Help is Hard to Find** (14069). Kill six worms and shock eight different trolls. Turn in one job and check that **Kaja'Cola** (25473) waits for the other.
2. Complete **Megs in Marketing** (28349) and take **Rolling with my Homies** (14071). Use the keys and drive up to Izzy, Gobber and Ace. Exit partway, then remount and check the seats. Try Punch It, the horn and the radio. After turn-in Megs can replace missing keys.
3. Take **Report for Tryouts** (24567), **Do it Yourself** (14070) and **Off to the Bank** from Candy (26712) or Chip (26711). Collect six crates for **The Replacements** (24488). Each of the four debtors should surrender, including after a heavy hit.
4. Turn in at the bank and take **The New You** (14109 or 14110). Get the three purchases through gossip with Gappy, Szabo and Missa. Each shop should stop offering its item after purchase.
5. Board the Buccaneer for **Necessary Roughness** (24502). Aim at moving sharks. Miss a shot and exit and reboard before finishing eight hits. Turn in remotely. Accept **Fourth and Goal** (24503) from the alert, or use Coach Crosscheck's offer (28414) if the alert is lost. Board again and aim between the smokestacks. Check the flyby and turn in **Give Sassy the News** (24520).
6. Finish the outfit and debt errands. Take **Life of the Party** from Candy (14113) or Chip (14153). Test an incorrect favor, a repeat, and an abandon and reaccept. Match ten guests. The action bar should clear. Defeat twelve **Pirate Party Crashers** (14115).
7. Take **The Uninvited Guest** (14116) upstairs to Gallywix and **A Bazillion Macaroons?!** (14120) outside to Sassy. Check the change of scenery and NPCs after each handoff.
8. For **Robbing Hoods** (14121), run over twelve Hired Looters. Visit Vinny Slapchop and check that his souvenir shop opens. Leave combat before trying the vault. For **The Great Bank Heist** (14122), use a vault, miss a prompt, try a wrong tool and exit and restart. Fill the meter with the five action buttons. Confirm both the vault and Personal Riches count.
9. For **Waltz Right In** (14123), check the disguise in the villa, watch for pigs and loot all three treasures. For **Liberate the Kaja'mite** (14124), bomb the deposits in the mine and loot twelve chunks. Check that Sassy waits for all four turn-ins.
10. For **447** (14125), try the panel early, then operate the generator, stove and upstairs bed. Use the panel again and wait outside for the Gasbot. The Claims Adjuster should appear when the sequence finishes.
11. Take **Life Savings** (14126), then speak with Sassy again to start the ride. Check the jump and dismount on the yacht. Use the mortar or rope ladder if needed. Turn in to Gallywix, watch or skip the movie and check the new home bind. Complete **Don't Go Into the Light!** (14239) with Doc Zapnozzle and check that Geargrinder Gizmo offers **Goblin Escape Pods**. Repeat once with a disconnect during the movie.

## What to verify on a client

The server tests used fresh male and female goblin warriors at normal XP rates. They simulated quest packets, moved characters between objectives, applied combat damage directly and reset cooldowns between casts. They exercised movie completion and the login recovery hook. They did not render the client, validate a real disconnect or test two players in the same phase.

- Check vehicle steering, targeting, camera pitch and collision along the getaway route. The football hits in the server test used explicit destinations.
- Check the outfit, guest emotes, Deathwing, fireworks, Gasbot and yacht scenes. The server test can check a spell cast or a packet without seeing or hearing it.
- For the [Hot Rod radio](https://www.wowhead.com/spell=66299/radio), the supplied SoundKitEntry data maps the radio file to client sound kit 23406. The [WoW community file list](https://github.com/wowdev/wow-listfile) supplied the file name for that lookup. Verify playback and stopping on exit.
- On warriors, the 7.3.5 class filters returned no equipment choice for packages 603 and 571 (Trouble in the Mines and Rolling with my Homies). Both quests awarded XP and advanced normally. Check the client reward panes, especially on other classes. The client package contents were left intact.
