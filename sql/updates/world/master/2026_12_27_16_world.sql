-- The ghoul's four buttons already exist on 26125. Provide the equivalent
-- abomination commands and the extra ranged guardian for All Will Serve.
UPDATE `creature_template` SET `spell1`=212333, `spell2`=212384, `spell3`=212336, `spell4`=212468,
    `unit_class`=4, `BaseAttackTime`=2000 WHERE `entry`=106848;
UPDATE `creature_template` SET `ScriptName`='npc_dk_risen_skulker', `RangeAttackTime`=2700 WHERE `entry`=99541;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_dk_pet_command','spell_dk_abomination_hook','spell_dk_all_will_serve','spell_dk_skulker_shot');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(47468,'spell_dk_pet_command'),
(47481,'spell_dk_pet_command'),
(47482,'spell_dk_pet_command'),
(47484,'spell_dk_pet_command'),
(212333,'spell_dk_pet_command'),
(212336,'spell_dk_pet_command'),
(212384,'spell_dk_pet_command'),
(212468,'spell_dk_pet_command'),
(212472,'spell_dk_abomination_hook'),
(212528,'spell_dk_abomination_hook'),
(194916,'spell_dk_all_will_serve'),
(212423,'spell_dk_skulker_shot');
