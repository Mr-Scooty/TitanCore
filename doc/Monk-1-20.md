# Monk levels 1–20 in Legion 7.3.5

The spell list comes from the client's `SkillLineAbility` (Monk 829, automatic acquisition), `SpecializationSpells` (268, 269 and 270), `SpellLevels` and `Talent` (tier 0). The server learns these through its existing level and specialization code. The world updates bind scripts to the spells the client already knows.

Use the rebuilt server with all branch updates applied in order. The Monk scripts use world updates `2026_12_27_00_world.sql` through `2026_12_27_03_world.sql`. Start a fresh character or log back in after updating. Level 10 is the first opportunity to switch out of the initial Windwalker specialization. For the neutral Pandaren route, see [The Wandering Isle](Wandering-Isle.md).

Run `mysql world < contrib/check_starter_spells.sql` with your connection options. The [read-only checks](../contrib/check_starter_spells.sql) cover both starter classes. They should return no rows. They include Chi Burst's paths, proc rules, Stagger, specialization cleanup and Zen Pilgrimage.

## Leveling checklist

| Level | Availability and behavior to check | What needed work |
| --- | --- | --- |
| 1 | Tiger Palm (100780) spends 50 Energy and grants 2 Chi as Windwalker. Check Parry, Dual Wield, Critical Strikes and the five-Chi cap. | The client passives supply the resource changes. A binding to a removed stance failed validation. |
| 3 | Blackout Kick (100784) costs 3 Chi on Windwalker. Build Chi with Tiger Palm and check the cost before and after level 12. | Removed the obsolete binding. The specialization supplies the cooldown modifier. |
| 5 | Roll (109132) has two charges, each recovering in 20 seconds. Try rolling forward, backward, against a wall and while rooted. | Added the direction auras and collision cancellation. Limited haste modifiers to their own charge categories. |
| 8 | Effuse (116694) heals the selected ally or the caster. | Corrected the attack power used for spells without an equipment requirement. |
| 10 | Windwalker and Mistweaver gain Rising Sun Kick (107428). Brewmaster gains Keg Smash (121253), Blackout Strike (205523) in place of Blackout Kick, and Brewmaster's Balance (245013). | Native damage, snare, override and armor effects. Keg Smash now also reduces brew recovery once per cast. Blackout Strike requires a suitable two-handed weapon. |
| 10 | Mistweaver gains Soothing Mist (193884). Cast Effuse, wait for the follow-up channel, then move or cast another spell. | Added the channel (115175) after a successful heal. |
| 12 | Windwalker gains Blackout Kick rank 2 (261916), reducing the cost to 2 Chi. Brewmaster and Windwalker gain 60% stronger Effuse (231602). | Native modifiers. |
| 12 | Mistweaver gains Enveloping Mist (124682) and Teachings of the Monastery (116645). Use Tiger Palm three times followed by Blackout Kick. | Enveloping Mist triggers Soothing Mist. Teachings stacks to three and each kick can reset Rising Sun Kick. |
| 13 | Provoke (115546) taunts and increases the victim's movement speed for 3 seconds. | The original taunt works. Added a missing-target guard. |
| 14 | Resuscitate (115178) offers a dead ally a 35% resurrection out of combat. Zen Pilgrimage (126892) travels to Peak of Serenity. | Native resurrection. Added departure storage and Return (126895). Check an ordinary round trip, a relog at the Peak, and walking out of the Peak without using Return. |
| 15 | Choose one of the first-row talents below. | All four choices needed server changes. |
| 16 | Windwalker gains Disable (116095). Apply it once, make a melee hit and apply it again. | The caster's melee hits refresh the slow. A second cast against a slowed target roots it. |
| 16 | Brewmaster gains Stagger (115069). At this level Tiger Palm costs 25 Energy. | Added the deferred damage pool and three severity indicators. The client supplies the cost reduction. |
| 18 | Crackling Jade Lightning (117952) channels Nature damage. Watch Energy on Windwalker and Brewmaster. | Fixed the attack power calculation. Removed an obsolete stance-based Chi proc. The separate knockback passive is learned at 40. |
| 20 | Windwalker gains Fists of Fury (113656) and Combat Conditioning (128595). Equip one-handed weapons. Turn during the channel and try moving. | Added five frontal pulses and Mortal Wounds on Rising Sun Kick. |
| 20 | Brewmaster gains Ironskin Brew (115308). Use several charges, then hit multiple enemies with Keg Smash and one with Tiger Palm. | Added stacking duration and recovery reductions. |
| 20 | Mistweaver gains Renewing Mist (115151). Cast it on a nearly full ally beside an injured ally. | Added the periodic heal and transfer on overheal. Check the remaining time after a jump and try with two monks. |

## Talent checks

- **Chi Burst (123986)** travels 40 yards forward. Place an enemy behind the monk, two enemies ahead and a wounded ally in the path. Check a single hit on each enemy ahead and healing on both the monk and ally.
- **Eye of the Tiger (196607)** is available to Windwalker and Brewmaster. A Tiger Palm hit grants the monk a heal over time and the enemy a damage effect. Switch targets with the next Tiger Palm. Only the new enemy should keep the damage effect. Blackout Kick alone should trigger neither effect.
- **Zen Pulse (124081)** replaces Eye of the Tiger for Mistweaver. Center it on an ally away from the caster. Each enemy damaged within 8 yards should produce one heal on that ally.
- **Chi Wave (115098)** can start on a friend or enemy. Each missile alternates damage and healing, with up to seven bounces within 25 yards of the last target. Check a lone enemy beside a wounded monk and then a group with several injured allies.

## Details worth checking against the client

- Stagger delays 40% of physical damage and 16% of magic damage for ten seconds, in half-second ticks. Ironskin raises these to 75% and 30%. It starts at six seconds and caps at eighteen. One Tiger Palm reduces recovery by one second and one Keg Smash by four seconds. Check that changing specialization clears the brew, pool and pending Teachings stacks.
- The client text for Combat Conditioning still mentions a positional Blackout Kick effect. Its referenced spell 128531 is absent from these data. The implementation follows [the Legion SimulationCraft monk module](https://github.com/simulationcraft/simc/blob/7742eb65075a74ebbd2e66799f122d7d58f121ce/engine/class_modules/sc_monk.cpp) for Mortal Wounds, Fists of Fury and Stagger.
- The client includes internal passives, specializations' stat filters and placeholders such as Disabling Technique (175697). These are not separate level-up buttons. The later Combo Breaker, Enveloping Mist healing bonus and Renewing Mist's Vivify proc remain gated by their respective ranks.
