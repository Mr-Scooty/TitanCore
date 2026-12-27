-- Death Grip and early Runic Power spenders.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_death_grip_jump','spell_dk_runic_power_spent');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(49575,'spell_dk_death_grip_jump'),
(49143,'spell_dk_runic_power_spent'),
(49998,'spell_dk_runic_power_spent'),
(47541,'spell_dk_runic_power_spent'),
(206940,'spell_dk_runic_power_spent');

-- Only Festering Wound damage (194311) grants 3 Runic Power. The
-- unrestricted client trigger currently fires on every melee ability.
DELETE FROM `spell_proc` WHERE `SpellId`=197147;
INSERT INTO `spell_proc` (`SpellId`,`SpellFamilyName`,`SpellFamilyMask3`,`ProcFlags`,`SpellTypeMask`,`SpellPhaseMask`,`AttributesMask`) VALUES
(197147,15,0x00800000,16,1,2,2);

-- The lower floor of the Acherus battle used a nonexistent phase, so
-- the core fell back to unphased spawns. The heroes' threat pulses put
-- Death Gate users in combat even after the campaign. Use Chapter V
-- (58354, phase 177) on both floors, including the paired teleporters.
UPDATE `creature` SET `PhaseId`=177 WHERE `map`=0 AND `PhaseId`=403
AND `id` IN (29588,29589,31084,31088,31089,31094,31098);
