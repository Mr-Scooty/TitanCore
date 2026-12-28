# Death Knights at levels 55–60 in Legion 7.3.5

Rebuild the server and apply all branch updates in order. The class scripts use world updates `2026_12_27_12_world.sql` through `2026_12_27_16_world.sql`. Follow the [starter campaign](Death-Knight-Starter.md) to unlock the quest abilities. The client data selects Unholy initially. Test Blood and Frost on separate characters or switch before claiming the weapon reward. Frost needs two one-handed weapons. Blood and Unholy use a two-handed weapon.

The tables use the supplied client's `SkillLineAbility` (796 and 960), `SpecializationSpells` (250–252), `SpellLevels` and `Talent` (rows 0–3). The level 55 entries include passives a new character already has. Internal stat and specialization auras are included in the server checks. The spellbook hides several of them.

Run `mysql world < contrib/check_starter_spells.sql` with your connection options. The [read-only checks](../contrib/check_starter_spells.sql) cover both starter classes. They should return no rows. They verify database bindings, proc rules, ground effects and summons. The in-game steps below cover the resulting behavior.

## Shared abilities

| Level | Check in game | Implementation |
| --- | --- | --- |
| 55 | Parry (82246), six ready runes and zero Runic Power. Spend six runes quickly. Watch three recharge at a time. | Retained the passive. Fixed initialization, queued recharge, haste changes, rune refunds, displayed counts and resource loading on login. |
| 55 | Death Grip (49576) pulls a mobile enemy to you. Blood also taunts it. | The Blood taunt (51399) increases threat against that enemy by 400% for three seconds. Check pull and taunt immunity separately. |
| 55 | Take a large hit, then use Death Strike (49998) within five seconds. Compare with a strike after the window expires. | Restored recent damage tracking, the minimum heal, Runic Power costs and the free Dark Succor strike. |
| 55+ | Use Runeforging (53428) and Rune of Razorice (53343) at the forge after the weapon quest. | The opening quests unlock the skill. Fixed the Frost damage modifier per stack and per caster. |
| 57 | Anti-Magic Shell (48707) absorbs magic, leaves physical damage alone and generates Runic Power. Icebound Fortitude (48792) reduces damage and grants stun immunity. | Corrected absorption and resource handling. Icebound Fortitude uses the existing spell effects. |
| 58 | Dark Command (56222) taunts. A qualifying kill as Frost or Unholy enables Dark Succor (178819). | Dark Command increases threat against that enemy by 400% for three seconds in all three specs. Check a free, stronger Death Strike at zero Runic Power after Dark Succor. |
| 60 | Wraith Walk (212552) clears roots and increases speed. Try attacking while it is active. | Uses the client movement, root removal and cancellation effects. |
| Quest | Death Gate (50977) becomes available through The Light of Dawn. Use it twice, from a different map after the campaign. | Fixed the destination, return position and interference from the phased Acherus battle. |

### Death Grip immunity regression check

In each specialization, place a mobile, passive non-boss enemy 15 yards away. Grant it `IMMUNITY_EFFECT` for `SPELL_EFFECT_213` (Death Grip jump 49575, effect 0). Cast Death Grip (49576). The enemy should stay in place. Blood should still apply its three-second taunt and threat bonus. Remove the immunity and cast again on the same enemy. It should land about three yards from the Death Knight.

Repeat as Blood with only taunt immunity. The pull should work without the taunt or threat bonus. With both immunities, the enemy should stay in place and gain no taunt aura.

### Taunt threat regression check

Have a second player lead threat on two enemies. Use `.debug threat` on each enemy from an observer account. Record the Death Knight's threat immediately after the taunt catches up to the leader. Measure subsequent increases separately from that initial change.

| Cast | Threat added for 100 base threat before, during and after the aura |
| --- | --- |
| Blood Death Grip or Dark Command | 1,000 → 5,000 → 1,000 with Veteran of the Third War |
| Frost or Unholy Dark Command | 100 → 500 → 100 |
| Frost or Unholy Death Grip | 100 → 100 → 100 |

The second player and the other enemy should stay at baseline. Overlap both Blood taunts and verify the multiplier stays at five until the last aura ends. An enemy immune to taunts should receive no bonus.

For healing, check a heal that generates threat against both enemies. Only the taunted enemy's share should increase. Death Strike's heal (45470) has the no-threat flag and should still generate zero threat.

## Blood

| Level | Abilities and tests |
| --- | --- |
| 55 | Plate Specialization (86537), Veteran of the Third War (48263) and Asphyxiate (221562). Check the stun and reduced incoming damage. |
| 55 | Heart Strike (206930) cleaves two enemies. Marrowrend (195182) adds three stacks of Bone Shield (195181), capped at ten. Watch the two-second limit on melee charge loss. Spells also receive the mitigation. |
| 56 | Blood Boil (50842) applies Blood Plague in a circle. Stand in your own Death and Decay (43265) to hit up to five enemies with Heart Strike. Step outside while the ground keeps ticking. |
| 57 | Dancing Rune Weapon (49028) adds parry and independently attacks. Check mirrored strikes, disease and extra Bone Shield charges without a second player resource cost. |
| 58 | Death's Caress (195292) damages and applies Blood Plague at range. |
| 60 | Vampiric Blood (55233) increases maximum health and healing received. Confirm both expire. |

The core already supplied the plate and veteran passives, the underlying attacks and the Vampiric Blood auras. Changes cover the stun handler, Bone Shield, cleave, ground damage, disease application, the summoned weapon and talent interactions.

## Frost

| Level | Abilities and tests |
| --- | --- |
| 55 | Dual Wield (674), Plate Specialization (86113), Runic Empowerment (81229). Spend Runic Power with runes depleted and watch for a rune refund. |
| 55 | Use Obliterate (49020) and Frost Strike (49143) with both weapons equipped. Howling Blast (49184) applies Frost Fever (195621) to the primary target and nearby enemies. Check secondary damage and periodic Runic Power. |
| 56 | Critical auto attacks can trigger Killing Machine (51128). The next Obliterate should benefit on both weapons, then consume one proc. |
| 57 | Pillar of Frost (51271) increases Strength and resists displacement. Empower Rune Weapon (47568) restores runes and power. Remorseless Winter (196770) follows you, damaging and slowing nearby enemies. |
| 59 | Rime (59057) can follow Obliterate. The next Howling Blast is stronger and costs no rune. Check that it consumes the buff. |

Retained the native dual wield, stat and Empower Rune Weapon effects. Fixed the Runic Empowerment roll, weapon and disease triggers, splash, free casts, the moving area and talent effects.

## Unholy

| Level | Abilities and tests |
| --- | --- |
| 55 | Plate Specialization (86536), Runic Corruption (51462) and Festering Wound resource passive (197147). Spend Runic Power to trigger faster rune regeneration. |
| 55 | Festering Strike (85948) adds two to four wounds up to eight. Scourge Strike (55090) deals physical and shadow damage and bursts one of your wounds. Each burst generates 3 Runic Power. Kill an enemy with wounds remaining. |
| 55 | Outbreak (77575) surrounds the target for six seconds. Move a fresh enemy within eight yards and watch Virulent Plague (191587) spread. Check eruptions during ticks and on death, with damage split among nearby enemies. |
| 55 | Raise Dead (46584) gives a ghoul. Check Claw, Gnaw, Leap and Huddle. Death Coil (47541) damages the enemy and gives your pet 10 Energy. |
| 56 | While standing in Death and Decay (43265), Scourge Strike cleaves enemies near the target and bursts their wounds individually. Repeat outside the area. |

Retained the existing plate passive, primary summon and Death Coil scripts. Repaired Runic Corruption, wound stacking, cleave restrictions, disease effects and pet commands.

Disable Claw autocast, dismiss and resummon the ghoul, then reconnect. Check that autocast stays off. Repeat with the abomination and check its four buttons. The server now saves the pet, its spells, auras and cooldowns in one database transaction and skips pet numbers still referenced by interrupted saves. It leaves existing character records intact.

## Talent choices

Test each column with a separate build. These are the four rows available by level 60.

| Spec and level | First | Second | Third |
| --- | --- | --- | --- |
| Blood 57 | Bloodworms spawn from critical auto attacks and heal on expiry or low health. | Heartbreaker grants power per target. | Blooddrinker drains health while moving. |
| Blood 58 | Rapid Decomposition speeds Death and Decay and grants power inside it. | Heart of Ice extends active Icebound Fortitude on Death Strike. | Spectral Deflection consumes another bone for large hits. |
| Blood 59 | Ossuary changes the Death Strike cost at five bones. | Blood Tap has two charges. Consuming bones shortens its recharge. | Anti-Magic Barrier temporarily raises maximum health. |
| Blood 60 | Mark of Blood heals the enemy's melee victim. | Red Thirst reduces the Vampiric Blood cooldown when power is spent. | Tombstone converts up to five bones into absorption and power. |
| Frost 57 | Shattering Strikes consumes five of your Razorice stacks for bonus Frost Strike damage. | Icy Talons stacks attack speed after Frost Strike. | Runic Attenuation generates power from auto attacks. |
| Frost 58 | Freezing Fog increases Howling Blast and Frost Fever damage. | Murderous Efficiency can refund a rune on consuming Killing Machine. | Horn of Winter restores both resources. |
| Frost 59 | Icecap shortens Pillar of Frost on critical strikes. | Glacial Advance travels in a straight line. Check one hit per enemy. | Avalanche triggers icicles from melee criticals during Pillar of Frost. |
| Frost 60 | Abomination's Might can stun on an Obliterate critical. | Blinding Sleet disorients enemies in a cone. | Winter is Coming counts hits per enemy during Pillar of Frost. |
| Unholy 57 | All Will Serve removes the Raise Dead cooldown and adds a ranged skeleton. | Bursting Sores strengthens wound damage and splashes other enemies. | Ebon Fever shortens the duration and tick interval and strengthens the disease. |
| Unholy 58 | Epidemic flares your infections, hits nearby enemies and leaves the diseases in place. | Pestilent Pustules restores a rune every eight bursts, even across targets. | Blighted Rune Weapon adds two wounds on each of five auto attacks. |
| Unholy 59 | Unholy Frenzy adds attack speed with each burst extending its duration. | Castigator adds wounds on Festering Strike criticals and bursts extras on Scourge Strike criticals. | Clawing Shadows replaces Scourge Strike with a ranged shadow attack. |
| Unholy 60 | Sludge Belcher replaces the ghoul. Check Cleaver, Smash, Hook and Protective Bile. | Asphyxiate stuns the enemy. | Debilitating Infestation slows enemies infected by Outbreak. |

### Glacial Advance regression check

At level 59 or 60, cast Glacial Advance (194913) on flat ground with two enemies 3.60 yards ahead. After the 100 ms spike, move one enemy to 3.90 yards before the 150 ms spike. Leave the other still. Check the combat log for one damage event from spell 195975 per enemy. Repeat one yard to either side of the centerline.

An enemy immune to the first spike should still take a hit if its immunity ends before it moves into the next spike. Cast again on the same enemies, then have two Frost Death Knights cast together. Each cast should hit each eligible enemy once.

## Reference points and remaining client checks

The [Legion Death Knight module](https://github.com/simulationcraft/simc/blob/7742eb65075a74ebbd2e66799f122d7d58f121ce/engine/class_modules/sc_death_knight.cpp) and [pet model](https://github.com/simulationcraft/simc/blob/7742eb65075a74ebbd2e66799f122d7d58f121ce/engine/player/sc_pet.cpp) provide cross-checks for proc behavior, wound interactions and inherited stats. Simulated pet damage is an estimate. The Skulker uses a 2.7-second attack interval, 230% of owner attack power and half damage to secondary targets. Where the database lacks an abomination stat row it uses the ghoul's row.

Compare the ground effects and combat log in the 7.3.5 client. The two eight-yard area templates for Death and Decay and Remorseless Winter were matched by shape, attachment and spell radius. Glacial Advance uses the client effect's 15-yard extent with 1.5-yard steps every 50 milliseconds. Check terrain, graphics, pet buttons after relogging and the cooldown display. On a target immune to pulling, Hook should move the abomination to the enemy. Server checks use simulated sessions, test opponents and controlled proc conditions. They cannot confirm client presentation or exact historical tuning.
