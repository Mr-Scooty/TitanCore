-- The two capital return auras select nearby civilians every four seconds.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (58533,58552) AND `ScriptName`='spell_dk_capital_reaction';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(58533,'spell_dk_capital_reaction'),
(58552,'spell_dk_capital_reaction');
