-- Mistweaver passives and Renewing Mist.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_monk_soothing_mist','spell_monk_teachings_of_the_monastery',
 'spell_monk_renewing_mist','spell_monk_renewing_mist_hot');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(116694,'spell_monk_soothing_mist'),
(124682,'spell_monk_soothing_mist'),
(116670,'spell_monk_soothing_mist'),
(116849,'spell_monk_soothing_mist'),
(100780,'spell_monk_teachings_of_the_monastery'),
(100784,'spell_monk_teachings_of_the_monastery'),
(228649,'spell_monk_teachings_of_the_monastery'),
(115151,'spell_monk_renewing_mist'),
(119611,'spell_monk_renewing_mist_hot');

-- Evaluate each tick after healing, including any overheal.
DELETE FROM `spell_proc` WHERE `SpellId` = 119611;
INSERT INTO `spell_proc` (`SpellId`,`ProcFlags`,`SpellTypeMask`,`Chance`) VALUES
(119611,0x80000,2,100);

-- Remove pending specialization-specific buffs when switching roles.
DELETE FROM `spell_linked_spell` WHERE (`spell_trigger`,`spell_effect`,`type`) IN
((-116645,-202090,0),(-115069,-215479,0));
INSERT INTO `spell_linked_spell` (`spell_trigger`,`spell_effect`,`type`,`comment`) VALUES
(-116645,-202090,0,'Remove Teachings stacks when leaving Mistweaver'),
(-115069,-215479,0,'Remove Ironskin Brew when leaving Brewmaster');
