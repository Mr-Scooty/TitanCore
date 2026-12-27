-- Blood Death Knights and the shared Death and Decay ground effect.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_dk_marrowrend','spell_dk_bone_shield','spell_dk_ossuary','spell_dk_tombstone','spell_dk_heart_strike',
 'spell_dk_heart_of_ice','spell_dk_dancing_rune_weapon','spell_dk_bloodworm_heal');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(195182,'spell_dk_marrowrend'),
(195181,'spell_dk_bone_shield'),
(219786,'spell_dk_ossuary'),
(219809,'spell_dk_tombstone'),
(206930,'spell_dk_heart_strike'),
(49998,'spell_dk_heart_of_ice'),
(49028,'spell_dk_dancing_rune_weapon'),
(206930,'spell_dk_dancing_rune_weapon'),
(195182,'spell_dk_dancing_rune_weapon'),
(50842,'spell_dk_dancing_rune_weapon'),
(195292,'spell_dk_dancing_rune_weapon'),
(49998,'spell_dk_dancing_rune_weapon'),
(197509,'spell_dk_bloodworm_heal');

-- Use the client's Bloodworms proc rate, restricted to critical auto attacks.
DELETE FROM `spell_proc` WHERE `SpellId`=195679;
INSERT INTO `spell_proc` (`SpellId`,`HitMask`) VALUES (195679,2);
UPDATE `creature_template` SET `ScriptName`='npc_dk_bloodworm' WHERE `entry`=99773;
UPDATE `creature_template` SET `ScriptName`='npc_dk_rune_weapon' WHERE `entry`=27893;

-- The eight-yard ground template is present in TDB, but its spell mapping is missing.
UPDATE `areatrigger_template` SET `ScriptName`='at_dk_death_and_decay' WHERE `Id`=9225;
DELETE FROM `spell_areatrigger` WHERE `SpellMiscId`=4485;
INSERT INTO `spell_areatrigger` (`SpellMiscId`,`AreaTriggerId`) VALUES (4485,9225);
