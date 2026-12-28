-- 447. Move the three appliances to the destruction phase and reveal the
-- Claims Adjuster only once the Gasbot has finished.
DELETE FROM `creature_queststarter` WHERE `id`=37598 AND `quest`=14125;
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~2, `ScriptName`='npc_kezan_gasbot' WHERE `entry`=37598;
UPDATE `gameobject` SET `PhaseId`=384 WHERE `map`=648 AND `id` IN (201733,201734,201735) AND `PhaseId`=169;
UPDATE `gameobject_template` SET `ScriptName`='go_kezan_gasbot_panel' WHERE `entry`=201736;
DELETE FROM `spell_area` WHERE `area`=4737 AND `quest_start`=14125 AND `spell`=49416;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`flags`,`quest_start_status`) VALUES (49416,4737,14125,3,2);

-- Life Savings. Sassy and the player's Hot Rod use the same four seats.
UPDATE `creature_template` SET `VehicleId`=448, `ScriptName`='npc_kezan_sassys_hot_rod' WHERE `entry`=37676;
DELETE FROM `gossip_menu_option` WHERE `MenuId`=10547 AND `OptionIndex`=0;
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionText`,`OptionType`,`OptionNpcFlag`)
VALUES (10547,0,'I''m ready, Sassy. Let''s go!',1,1);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=10547 AND `SourceEntry`=0)
 OR (`SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=70321);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(15,10547,0,47,0,14126,10,0,'Sassy - Life Savings taken'),
(15,10547,0,31,1,3,34668,253292,'Sassy - At KTC Headquarters'),
(13,1,70321,31,0,3,34668,0,'Life Savings - Summon Hot Rod by Sassy');
DELETE FROM `smart_scripts` WHERE `entryorguid`=34668 AND `source_type`=0 AND `id` IN (17,18);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(34668,0,17,18,62,10547,85,70321,2,7,'Sassy Hardwrench - On gossip selection - Summon getaway car'),
(34668,0,18,0,61,0,72,0,0,7,'Sassy Hardwrench - Close gossip');

-- The boarding mortar and rope ladder provide a way back onto the yacht.
UPDATE `gameobject_template` SET `ScriptName`='go_kezan_yacht' WHERE `entry` IN (201791,207355);
DELETE FROM `spell_target_position` WHERE `ID`=70390 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` VALUES (70390,0,648,-7859.0,1838.5,7.8,0);

-- The two islands share a map. Enter phase 170 at the wreck, not on Kezan.
DELETE FROM `phase_area` WHERE `AreaId`=4721 AND `PhaseId`=170;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (4721,170,'The Lost Isles - Life Savings shipwreck');

-- The two empty key records award item 46856. Keep a replacement available
-- from Megs while the player can still use the Hot Rod.
DELETE FROM `gossip_menu_option` WHERE `MenuId`=10595 AND `OptionIndex`=0;
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionText`,`OptionType`,`OptionNpcFlag`)
VALUES (10595,0,'Megs, I lost my keys. Can I get another set?',1,1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10595 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(15,10595,0,47,14071,74,0,0,'Megs - Rolling with my Homies taken or rewarded'),
(15,10595,0,47,14126,1,0,0,'Megs - Before Life Savings'),
(15,10595,0,2,46856,1,1,1,'Megs - No Hot Rod keys in bags or bank');
DELETE FROM `smart_scripts` WHERE `entryorguid`=34874 AND `source_type`=0 AND `id` IN (7,8);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(34874,0,7,8,62,10595,56,46856,1,7,'Megs Dreadshredder - On gossip selection - Replace lost keys'),
(34874,0,8,0,61,0,72,0,0,7,'Megs Dreadshredder - Close gossip');

DELETE FROM `spell_script_names` WHERE `spell_id`=70321 AND `ScriptName`='spell_kezan_hot_rod';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (70321,'spell_kezan_hot_rod');
