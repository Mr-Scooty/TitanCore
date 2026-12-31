-- Jade Forest - Guerrillas in our Midst and Burning Down the House
DELETE FROM `quest_template_addon` WHERE `ID` IN (29966);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29966,29943,0,0,1);

-- Area group 3159 - Nazgrim stays through the handoff between quests
DELETE FROM `spell_area` WHERE (`spell`,`area`,`quest_start`) IN ((106181,5950,29943),(106181,5951,29943),(106181,5952,29943),(106181,5953,29943),(106181,5961,29943));
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`) VALUES
(106181,5950,29943,74,29966,9),
(106181,5951,29943,74,29966,9),
(106181,5952,29943,74,29966,9),
(106181,5953,29943,74,29966,9),
(106181,5961,29943,74,29966,9);
DELETE FROM `spell_area` WHERE (`spell`,`area`,`quest_start`) IN ((106244,5952,29966));
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`) VALUES
(106244,5952,29966,2);

-- Field hand-in, recovery and replacement grog
DELETE FROM `npc_text` WHERE `ID` IN (870068);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870068,1,55245);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53027,870068));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53027,870068);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53027,0),(53027,1));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53027,0,0,'Are you coming?',61016,1,1),
(53027,1,0,'Have any more grog?',55247,1,1);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((106188,'spell_jade_near_nazgrim'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(106188,'spell_jade_near_nazgrim');
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (56303,56490);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56303,80,90),
(56490,80,90);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (56303);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(56303,0,0,0,100,2000,4000,12000,16000,11,86603,0,1,'Alliance Infiltrator - In combat - Cast Stealth'),
(56303,0,1,0,100,8000,10000,20000,24000,11,115320,0,1,'Alliance Infiltrator - In combat - Cast Throwing Stars');

-- Nazgrim's Grog requires the Alliance Campfire spell focus (1744)
DELETE FROM `gameobject_addon` WHERE `guid` IN (305092,305093,305094,305095,305096,305097,305098,305099,305100);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES
(305092,8,1000),
(305093,8,1000),
(305094,8,1000),
(305095,8,1000),
(305096,8,1000),
(305097,8,1000),
(305098,8,1000),
(305099,8,1000),
(305100,8,1000);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((106243,'spell_jade_nazgrim_grog'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(106243,'spell_jade_nazgrim_grog');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (106209,106243);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,106209,31,3,56303,'Nazgrim''s Axe Chop - Alliance Infiltrator'),
(13,2,106243,31,3,56509,'Nazgrim''s Grog - Alliance Camp'),
(13,4,106243,31,3,56490,'Nazgrim''s Grog - General Nazgrim');

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,958),(5785,959),(5785,960));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,958,'The Dookin'' Grounds - Alliance infiltrators'),
(5785,959,'The Scenic Overlook - Alliance camp'),
(5785,960,'The Scenic Overlook - grog fire');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=948 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=958 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=959 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=960 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,948,5785,0,6,67,0,0,'Grookin Hill - Nazgrim at his post unless he is accompanying you'),
(26,948,5785,0,47,29936,66,0,'Grookin Hill - Nazgrim at his post unless he is accompanying you'),
(26,948,5785,0,1,106188,0,1,'Grookin Hill - Nazgrim at his post unless he is accompanying you'),
(26,958,5785,0,6,67,0,0,'The Dookin'' Grounds - Alliance infiltrators'),
(26,958,5785,0,47,29943,74,0,'The Dookin'' Grounds - Alliance infiltrators'),
(26,959,5785,0,6,67,0,0,'The Scenic Overlook - Alliance camp'),
(26,959,5785,0,47,29966,10,0,'The Scenic Overlook - Alliance camp'),
(26,960,5785,0,6,67,0,0,'The Scenic Overlook - grog fire'),
(26,960,5785,0,47,29966,2,0,'The Scenic Overlook - grog fire');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_nazgrim' WHERE `Entry` IN (56339);
UPDATE `creature_template` SET `ScriptName`='npc_jade_nazgrim',`npcflag`=3 WHERE `Entry` IN (56490);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `Entry` IN (56303);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 468030 AND 468050;
DELETE FROM `creature` WHERE `guid` BETWEEN 468030 AND 468050;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(468030,56303,870,958,-1,0,1,1233.22,-531.542,327.375,2.63049,45,3,1,0,0,''),
(468031,56303,870,958,-1,0,1,1227.17,-458.45,318.591,3.32949,45,3,1,0,0,''),
(468032,56303,870,958,-1,0,1,1203.11,-464.458,318.43,4.61362,45,3,1,0,0,''),
(468033,56303,870,958,-1,0,1,1170.84,-482.111,309.099,4.47421,45,3,1,0,0,''),
(468034,56303,870,958,-1,0,1,1154.27,-501.211,306.806,5.86044,45,3,1,0,0,''),
(468035,56303,870,958,-1,0,1,1172.59,-539.875,320.752,0.103473,45,3,1,0,0,''),
(468036,56303,870,958,-1,0,1,1192.05,-571.851,326.665,1.06166,45,3,1,0,0,''),
(468037,56303,870,958,-1,0,1,1200.86,-607.748,328.339,5.6955,45,3,1,0,0,''),
(468038,56303,870,958,-1,0,1,1218.42,-624.635,327.233,6.26688,45,3,1,0,0,''),
(468039,56303,870,958,-1,0,1,1214.03,-658.339,329.8,5.92523,45,3,1,0,0,''),
(468040,56303,870,958,-1,0,1,1263.19,-652.79,328.115,1.45631,45,3,1,0,0,''),
(468041,56303,870,958,-1,0,1,1303.01,-648.657,331.099,1.58001,45,3,1,0,0,''),
(468042,56303,870,958,-1,0,1,1265.82,-685.228,326.698,2.50286,45,3,1,0,0,''),
(468043,56303,870,958,-1,0,1,1215.98,-691.171,325.354,1.99431,45,3,1,0,0,''),
(468044,56303,870,958,-1,0,1,1192.23,-686.928,329.022,0.132917,45,3,1,0,0,''),
(468045,56303,870,958,-1,0,1,1316.41,-629.437,335.712,5.52989,45,3,1,0,0,''),
(468046,56303,870,958,-1,0,1,1293.44,-628.172,330.397,3.70149,45,3,1,0,0,''),
(468047,56303,870,958,-1,0,1,1359.02,-641.4,336.476,2.46177,45,3,1,0,0,''),
(468048,56303,870,958,-1,0,1,1344.18,-703.583,330.884,1.64896,45,3,1,0,0,''),
(468049,56303,870,958,-1,0,1,1353.36,-601.966,339.293,5.7956,45,3,1,0,0,''),
(468050,56509,870,959,-1,0,0,1127.41,-600.644,397.177,0,60,0,0,0,0,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 305090 AND 305100;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(305090,212404,870,959,-1,1127.18,-600.807,397.125,2.13803,0,0,0.876727,0.480988,30,255,1,''),
(305091,209913,870,959,-1,1127.41,-600.644,397.177,0,0,0,0,0,30,255,1,''),
(305092,209915,870,960,-1,1132.68,-590.236,397.124,0,0,0,0,1,30,255,1,''),
(305093,209915,870,960,-1,1127.56,-600.705,397.124,0,0,0,0,1,30,255,1,''),
(305094,209916,870,960,-1,1140.35,-600.724,397.16,0,0,0,0,1,30,255,1,''),
(305095,209916,870,960,-1,1131.74,-610.637,396.755,0,0,0,0,1,30,255,1,''),
(305096,209916,870,960,-1,1133.17,-586.276,398.391,0,0,0,0,1,30,255,1,''),
(305097,209916,870,960,-1,1117.74,-594.318,397.576,0,0,0,0,1,30,255,1,''),
(305098,209916,870,960,-1,1138.34,-588.033,398.391,0,0,0,0,1,30,255,1,''),
(305099,209916,870,960,-1,1125.29,-615.847,398.283,0,0,0,0,1,30,255,1,''),
(305100,209916,870,960,-1,1126.95,-585.535,397.124,0,0,0,0,1,30,255,1,'');
