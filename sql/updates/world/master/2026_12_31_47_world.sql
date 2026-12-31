-- Paint it Red! - channel Full Autofire and resolve its Shredder Rounds on impact
UPDATE `creature_template` SET `spell1`=130163 WHERE `entry`=66183;
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN
((130973,'spell_jade_bombardment'),(130162,'spell_jade_bombardment'),(130163,'spell_jade_full_autofire'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(130162,'spell_jade_bombardment'),
(130163,'spell_jade_full_autofire');
