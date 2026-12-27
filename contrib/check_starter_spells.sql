-- Read-only checks for the 7.3.5 Monk (1–20) and Death Knight (55–60).
-- Run against the world database. Every result should be empty.
-- Spell learning, ranks and talent eligibility come from the client's DB2s.

-- Check the scripts that the core needs in addition to DB2 effects.
WITH expected (spell_id, script_name) AS
(
    SELECT 100780, 'spell_monk_brew_cooldown'
    UNION ALL SELECT 121253, 'spell_monk_brew_cooldown'
    UNION ALL SELECT 115098, 'spell_monk_chi_wave'
    UNION ALL SELECT 132464, 'spell_monk_chi_wave_missile'
    UNION ALL SELECT 132467, 'spell_monk_chi_wave_missile'
    UNION ALL SELECT 117959, 'spell_monk_crackling_jade_lightning_knockback_proc_aura'
    UNION ALL SELECT 116095, 'spell_monk_disable'
    UNION ALL SELECT 116095, 'spell_monk_disable_aura'
    UNION ALL SELECT 113656, 'spell_monk_fists_of_fury'
    UNION ALL SELECT 115308, 'spell_monk_ironskin_brew'
    UNION ALL SELECT 115546, 'spell_monk_provoke'
    UNION ALL SELECT 115151, 'spell_monk_renewing_mist'
    UNION ALL SELECT 119611, 'spell_monk_renewing_mist_hot'
    UNION ALL SELECT 185099, 'spell_monk_rising_sun_kick'
    UNION ALL SELECT 109132, 'spell_monk_roll'
    UNION ALL SELECT 116670, 'spell_monk_soothing_mist'
    UNION ALL SELECT 116694, 'spell_monk_soothing_mist'
    UNION ALL SELECT 116849, 'spell_monk_soothing_mist'
    UNION ALL SELECT 124682, 'spell_monk_soothing_mist'
    UNION ALL SELECT 115069, 'spell_monk_stagger'
    UNION ALL SELECT 124255, 'spell_monk_stagger_damage'
    UNION ALL SELECT 100780, 'spell_monk_teachings_of_the_monastery'
    UNION ALL SELECT 100784, 'spell_monk_teachings_of_the_monastery'
    UNION ALL SELECT 228649, 'spell_monk_teachings_of_the_monastery'
    UNION ALL SELECT 126892, 'spell_monk_zen_pilgrimage'
    UNION ALL SELECT 126896, 'spell_monk_zen_pilgrimage_aura'
    UNION ALL SELECT 126895, 'spell_monk_zen_pilgrimage_return'
    UNION ALL SELECT 124081, 'spell_monk_zen_pulse'
    UNION ALL SELECT 212472, 'spell_dk_abomination_hook'
    UNION ALL SELECT 212528, 'spell_dk_abomination_hook'
    UNION ALL SELECT 207161, 'spell_dk_abominations_might'
    UNION ALL SELECT 194916, 'spell_dk_all_will_serve'
    UNION ALL SELECT 48707, 'spell_dk_anti_magic_shell'
    UNION ALL SELECT 207142, 'spell_dk_avalanche'
    UNION ALL SELECT 50842, 'spell_dk_blood_boil'
    UNION ALL SELECT 197509, 'spell_dk_bloodworm_heal'
    UNION ALL SELECT 195181, 'spell_dk_bone_shield'
    UNION ALL SELECT 207305, 'spell_dk_castigator'
    UNION ALL SELECT 49028, 'spell_dk_dancing_rune_weapon'
    UNION ALL SELECT 49998, 'spell_dk_dancing_rune_weapon'
    UNION ALL SELECT 50842, 'spell_dk_dancing_rune_weapon'
    UNION ALL SELECT 195182, 'spell_dk_dancing_rune_weapon'
    UNION ALL SELECT 195292, 'spell_dk_dancing_rune_weapon'
    UNION ALL SELECT 206930, 'spell_dk_dancing_rune_weapon'
    UNION ALL SELECT 43265, 'spell_dk_death_and_decay'
    UNION ALL SELECT 47541, 'spell_dk_death_coil'
    UNION ALL SELECT 52751, 'spell_dk_death_gate'
    UNION ALL SELECT 49576, 'spell_dk_death_grip_initial'
    UNION ALL SELECT 49575, 'spell_dk_death_grip_jump'
    UNION ALL SELECT 49998, 'spell_dk_death_strike'
    UNION ALL SELECT 207317, 'spell_dk_epidemic'
    UNION ALL SELECT 85948, 'spell_dk_festering_strike'
    UNION ALL SELECT 195758, 'spell_dk_festering_strike'
    UNION ALL SELECT 194310, 'spell_dk_festering_wound'
    UNION ALL SELECT 49143, 'spell_dk_frost_strike'
    UNION ALL SELECT 194913, 'spell_dk_glacial_advance'
    UNION ALL SELECT 195975, 'spell_dk_glacial_spike'
    UNION ALL SELECT 49998, 'spell_dk_heart_of_ice'
    UNION ALL SELECT 206930, 'spell_dk_heart_strike'
    UNION ALL SELECT 49184, 'spell_dk_howling_blast'
    UNION ALL SELECT 237680, 'spell_dk_howling_blast_splash'
    UNION ALL SELECT 207126, 'spell_dk_icecap'
    UNION ALL SELECT 195182, 'spell_dk_marrowrend'
    UNION ALL SELECT 49020, 'spell_dk_obliterate'
    UNION ALL SELECT 219786, 'spell_dk_ossuary'
    UNION ALL SELECT 77575, 'spell_dk_outbreak'
    UNION ALL SELECT 196782, 'spell_dk_outbreak_miasma'
    UNION ALL SELECT 196780, 'spell_dk_outbreak_spread'
    UNION ALL SELECT 194917, 'spell_dk_pestilent_pustules'
    UNION ALL SELECT 47468, 'spell_dk_pet_command'
    UNION ALL SELECT 47481, 'spell_dk_pet_command'
    UNION ALL SELECT 47482, 'spell_dk_pet_command'
    UNION ALL SELECT 47484, 'spell_dk_pet_command'
    UNION ALL SELECT 212333, 'spell_dk_pet_command'
    UNION ALL SELECT 212336, 'spell_dk_pet_command'
    UNION ALL SELECT 212384, 'spell_dk_pet_command'
    UNION ALL SELECT 212468, 'spell_dk_pet_command'
    UNION ALL SELECT 46584, 'spell_dk_raise_dead'
    UNION ALL SELECT 196771, 'spell_dk_remorseless_winter'
    UNION ALL SELECT 59057, 'spell_dk_rime'
    UNION ALL SELECT 47541, 'spell_dk_runic_power_spent'
    UNION ALL SELECT 49143, 'spell_dk_runic_power_spent'
    UNION ALL SELECT 49998, 'spell_dk_runic_power_spent'
    UNION ALL SELECT 206940, 'spell_dk_runic_power_spent'
    UNION ALL SELECT 55090, 'spell_dk_scourge_strike'
    UNION ALL SELECT 70890, 'spell_dk_scourge_strike'
    UNION ALL SELECT 207311, 'spell_dk_scourge_strike'
    UNION ALL SELECT 212423, 'spell_dk_skulker_shot'
    UNION ALL SELECT 219809, 'spell_dk_tombstone'
    UNION ALL SELECT 207267, 'spell_dk_unholy_splash'
    UNION ALL SELECT 215969, 'spell_dk_unholy_splash'
    UNION ALL SELECT 55233, 'spell_dk_vampiric_blood'
    UNION ALL SELECT 191685, 'spell_dk_virulent_eruption'
    UNION ALL SELECT 191587, 'spell_dk_virulent_plague'
)
SELECT e.spell_id, e.script_name AS missing_script
FROM expected e LEFT JOIN spell_script_names s ON s.spell_id=e.spell_id AND s.ScriptName=e.script_name
WHERE s.spell_id IS NULL;

SELECT spell_id, ScriptName AS obsolete_script FROM spell_script_names
WHERE ScriptName='spell_monk_crackling_jade_lightning'
   OR (spell_id IN (100780,100784,205523) AND ScriptName='spell_gen_trigger_exclude_caster_aura_spell');

-- Trigger restrictions matter even when the spell itself is present.
WITH procs (id, family, mask0, mask1, mask2, mask3, flags, types, phase, hits, attributes, chance) AS
(
    SELECT 116095,0,0,0,0,0,40,1,0,0,0,100 -- Disable
    UNION ALL SELECT 119611,0,0,0,0,0,524288,2,0,0,0,100 -- Renewing Mist
    UNION ALL SELECT 196607,53,1024,0,0,0,16,1,2,0,0,100 -- Eye of the Tiger
    UNION ALL SELECT 195679,0,0,0,0,0,0,0,0,2,0,0 -- Bloodworms
    UNION ALL SELECT 51128,0,0,0,0,0,4,0,0,2,0,0 -- Killing Machine
    UNION ALL SELECT 59057,15,32768,131072,0,0,16,0,2,0,0,0 -- Rime
    UNION ALL SELECT 195621,15,0,67108864,0,0,262144,1,0,0,0,0 -- Frost Fever
    UNION ALL SELECT 207126,15,32768,131076,0,0,16,1,2,2,2,0 -- Icecap
    UNION ALL SELECT 207142,0,0,0,0,0,20,1,2,2,2,0 -- Avalanche
    UNION ALL SELECT 207161,15,0,131072,0,0,16,1,2,2,2,0 -- Abomination's Might
    UNION ALL SELECT 197147,15,0,0,0,8388608,16,1,2,0,2,0 -- Festering Wound
    UNION ALL SELECT 207305,15,0,134217728,640,0,16,1,2,2,2,100 -- Castigator
)
SELECT e.id AS incorrect_proc FROM procs e LEFT JOIN spell_proc p ON p.SpellId=e.id
WHERE p.SpellId IS NULL OR
    (p.SpellFamilyName,p.SpellFamilyMask0,p.SpellFamilyMask1,p.SpellFamilyMask2,p.SpellFamilyMask3,
     p.ProcFlags,p.SpellTypeMask,p.SpellPhaseMask,p.HitMask,p.AttributesMask,p.Chance)
    <> (e.family,e.mask0,e.mask1,e.mask2,e.mask3,e.flags,e.types,e.phase,e.hits,e.attributes,e.chance);

-- Chi Burst travels along two paths. Death and Decay stays on the ground.
-- Remorseless Winter moves with the knight.
WITH effects (misc, template_id, radius, flags, script, travel_ms) AS
(
    SELECT 1315,5300,5,8,'at_monk_chi_burst',1000
    UNION ALL SELECT 1316,5302,5,8,'at_monk_chi_burst',1000
    UNION ALL SELECT 4485,9225,8,0,'at_dk_death_and_decay',0
    UNION ALL SELECT 6917,11420,8,4,'',0
)
SELECT e.misc, e.template_id AS expected_template
FROM effects e
LEFT JOIN spell_areatrigger s ON s.SpellMiscId=e.misc
LEFT JOIN areatrigger_template t ON t.Id=s.AreaTriggerId
WHERE t.Id IS NULL OR t.Id<>e.template_id OR t.Type<>0 OR t.Flags<>e.flags
   OR t.ScriptName<>e.script OR t.Data0<>e.radius OR t.Data1<>e.radius OR s.TimeToTarget<>e.travel_ms
   OR (e.travel_ms>0 AND (SELECT COUNT(*) FROM spell_areatrigger_splines p WHERE p.SpellMiscId=e.misc
       AND p.Idx BETWEEN 0 AND 8 AND p.X=p.Idx*5 AND p.Y=0 AND p.Z=0)<>9);

SELECT 'Stagger mitigation' AS missing_effect
WHERE NOT EXISTS (SELECT 1 FROM spell_custom_attr WHERE entry=124255 AND (attributes & 32768)<>0)
UNION ALL SELECT 'Zen Pilgrimage return'
WHERE NOT EXISTS (SELECT 1 FROM spell_area WHERE spell=126896 AND area=6081 AND aura_spell=126893 AND flags=3)
UNION ALL SELECT 'Teachings cleanup'
WHERE NOT EXISTS (SELECT 1 FROM spell_linked_spell WHERE spell_trigger=-116645 AND spell_effect=-202090 AND type=0)
UNION ALL SELECT 'Ironskin cleanup'
WHERE NOT EXISTS (SELECT 1 FROM spell_linked_spell WHERE spell_trigger=-115069 AND spell_effect=-215479 AND type=0);

WITH summons (id, script) AS
(
    SELECT 99773,'npc_dk_bloodworm'
    UNION ALL SELECT 27893,'npc_dk_rune_weapon'
    UNION ALL SELECT 99541,'npc_dk_risen_skulker'
    UNION ALL SELECT 26125,'npc_pet_dk_guardian'
    UNION ALL SELECT 106848,''
)
SELECT s.id AS incorrect_summon FROM summons s LEFT JOIN creature_template c ON c.entry=s.id
WHERE c.entry IS NULL OR c.ScriptName<>s.script
   OR (s.id=99541 AND c.RangeAttackTime<>2700)
   OR (s.id=26125 AND (c.spell1,c.spell2,c.spell3,c.spell4)<>(47468,47484,47481,47482))
   OR (s.id=106848 AND (c.spell1,c.spell2,c.spell3,c.spell4,c.unit_class,c.BaseAttackTime)<>(212333,212384,212336,212468,4,2000));
