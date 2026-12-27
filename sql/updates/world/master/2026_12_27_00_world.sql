-- Monk class spells and Windwalker through level 20 (7.3.5).
-- The old Stance of the Spirited Crane and its Chi proc are gone. The
-- channel's damage and periodic energy costs are supplied by the client.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_monk_crackling_jade_lightning','spell_monk_roll','spell_monk_zen_pilgrimage',
 'spell_monk_zen_pilgrimage_aura','spell_monk_zen_pilgrimage_return','spell_monk_disable',
 'spell_monk_disable_aura','spell_monk_rising_sun_kick','spell_monk_fists_of_fury');

-- These bindings refer to an obsolete stance spell (115070).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (100780,100784,205523)
  AND `ScriptName` = 'spell_gen_trigger_exclude_caster_aura_spell';

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(109132,'spell_monk_roll'),
(126892,'spell_monk_zen_pilgrimage'),
(126896,'spell_monk_zen_pilgrimage_aura'),
(126895,'spell_monk_zen_pilgrimage_return'),
(116095,'spell_monk_disable'),
(116095,'spell_monk_disable_aura'),
(185099,'spell_monk_rising_sun_kick'),
(113656,'spell_monk_fists_of_fury');

-- Disable's snare and periodic dummy aren't among the auto-generated proc
-- aura types. Listen for successful melee swings and melee spell hits.
DELETE FROM `spell_proc` WHERE `SpellId` = 116095;
INSERT INTO `spell_proc` (`SpellId`,`ProcFlags`,`SpellTypeMask`,`Chance`) VALUES
(116095,40,1,100);

-- Grant Return only to monks arriving with a saved departure point.
DELETE FROM `spell_area` WHERE `spell` = 126896 AND `area` = 6081 AND `aura_spell` = 126893;
INSERT INTO `spell_area` (`spell`,`area`,`aura_spell`,`flags`) VALUES (126896,6081,126893,3);
