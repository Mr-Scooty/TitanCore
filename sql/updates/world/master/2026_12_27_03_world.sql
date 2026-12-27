-- First talent tier for all monk specializations.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_monk_chi_wave','spell_monk_chi_wave_missile','spell_monk_zen_pulse');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(115098,'spell_monk_chi_wave'),
(132464,'spell_monk_chi_wave_missile'),
(132467,'spell_monk_chi_wave_missile'),
(124081,'spell_monk_zen_pulse');

-- Eye of the Tiger only procs from Tiger Palm (monk family bit 10).
DELETE FROM `spell_proc` WHERE `SpellId` = 196607;
INSERT INTO `spell_proc` (`SpellId`,`SpellFamilyName`,`SpellFamilyMask0`,`ProcFlags`,`SpellTypeMask`,`SpellPhaseMask`,`Chance`) VALUES
(196607,53,0x400,0x10,1,2,100);

-- Chi Burst. Offset points are rotated to face the caster's launch direction.
UPDATE `areatrigger_template` SET `ScriptName` = 'at_monk_chi_burst' WHERE `Id` IN (5300,5302);
DELETE FROM `spell_areatrigger_splines` WHERE `SpellMiscId` IN (1315,1316);
DELETE FROM `spell_areatrigger` WHERE `SpellMiscId` IN (1315,1316);
INSERT INTO `spell_areatrigger` (`SpellMiscId`,`AreaTriggerId`,`TimeToTarget`,`TimeToTargetScale`) VALUES
(1315,5300,1000,1000),
(1316,5302,1000,1000);
INSERT INTO `spell_areatrigger_splines` (`SpellMiscId`,`Idx`,`X`,`Y`,`Z`) VALUES
(1315,0,0,0,0),(1315,1,5,0,0),(1315,2,10,0,0),(1315,3,15,0,0),(1315,4,20,0,0),
(1315,5,25,0,0),(1315,6,30,0,0),(1315,7,35,0,0),(1315,8,40,0,0),
(1316,0,0,0,0),(1316,1,5,0,0),(1316,2,10,0,0),(1316,3,15,0,0),(1316,4,20,0,0),
(1316,5,25,0,0),(1316,6,30,0,0),(1316,7,35,0,0),(1316,8,40,0,0);
