-- Death Coil for the Soul Prison and Death's Challenge initiates.
DELETE FROM `spell_script_names` WHERE `spell_id`=52375 AND `ScriptName`='spell_acherus_initiate_death_coil';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (52375,'spell_acherus_initiate_death_coil');
