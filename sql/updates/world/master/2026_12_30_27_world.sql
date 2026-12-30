-- Recruiter Lee's account unlock and Elysiana's first recollection.
UPDATE `creature_template` SET `npcflag`=3,`gossip_menu_id`=20486 WHERE `entry`=107934;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=20489 AND `OptionIndex`=0;
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextID`,`OptionType`,`OptionNpcFlag`)
VALUES (20489,0,0,'I want to experience the Broken Shore and its aftermath.',123227,1,1);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_legion_recruiter_lee' WHERE `entry` IN (107934);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((227952,'spell_legion_skip_introduction'), (180823,'spell_elysiana_revisit_chapter'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(227952,'spell_legion_skip_introduction'),
(180823,'spell_elysiana_revisit_chapter');

-- The alt shortcut issues quest 44184 at Krasus' Landing. Neither
-- version of the teleport should reward the same character twice.
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=44184;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` IN (44184,44663);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` IN (40519,42782,42740) AND `ConditionValue1`=44659;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=1519 AND `SourceGroup` IN (169,6666,6821) AND `ConditionValue1`=44659;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(19,0,44184,0,8,44500,0,0,'In the Blink of an Eye - introduction or skip complete'),
(19,0,44184,0,47,44663,74,1,'In the Blink of an Eye - only one destination quest'),
(19,0,44184,1,8,44659,0,0,'In the Blink of an Eye - introduction or skip complete'),
(19,0,44184,1,47,44663,74,1,'In the Blink of an Eye - only one destination quest'),
(19,0,44663,0,8,44120,0,0,'In the Blink of an Eye - introduction or skip complete'),
(19,0,44663,0,47,44184,74,1,'In the Blink of an Eye - only one destination quest'),
(19,0,44663,1,8,40605,0,0,'In the Blink of an Eye - introduction or skip complete'),
(19,0,44663,1,47,44184,74,1,'In the Blink of an Eye - only one destination quest'),
(19,0,44663,2,8,44473,0,0,'In the Blink of an Eye - introduction or skip complete'),
(19,0,44663,2,47,44184,74,1,'In the Blink of an Eye - only one destination quest'),
(19,0,44663,3,8,41002,0,0,'In the Blink of an Eye - introduction or skip complete'),
(19,0,44663,3,47,44184,74,1,'In the Blink of an Eye - only one destination quest'),
(19,0,40519,0,8,44659,0,1,'Begin skipped invasion quests at the archive'),
(19,0,42782,0,8,44659,0,1,'Begin skipped invasion quests at the archive'),
(19,0,42740,0,8,44659,0,1,'Begin skipped invasion quests at the archive'),
(26,169,1519,0,8,44659,0,1,'Stormwind - stand down after the shortcut'),
(26,6666,1519,0,8,44659,0,1,'Stormwind - stand down after the shortcut'),
(26,6821,1519,0,8,44659,0,1,'Stormwind - stand down after the shortcut');
