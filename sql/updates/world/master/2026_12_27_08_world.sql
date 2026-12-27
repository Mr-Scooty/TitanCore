-- An interrupted ride must not leave the launch point phased out.
DELETE FROM `spell_script_names` WHERE `spell_id`=105002 AND `ScriptName`='spell_isle_balloon_ride';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (105002,'spell_isle_balloon_ride');
