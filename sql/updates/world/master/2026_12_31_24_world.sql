-- Jade Forest - From Pearlfin Village and Grookin Hill to Dawn's Blossom
DELETE FROM `quest_template_addon` WHERE `ID` IN (30015);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(30015,29966,0,0,1);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_dawns_blossom' WHERE `ID` IN (29922,30015);

-- Ut-Nam uses the original menu 13538. The Grookin Flapmaster has a different invitation.
DELETE FROM `npc_text` WHERE `ID` IN (870066);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870066,1,63619);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53025,870066));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53025,870066);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53025,0),(53025,1));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53025,0,0,'Show me where I can fly.',12271,1,1),
(53025,1,0,'Send me to Dawn''s Blossom.',63620,1,1);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (56737,60952,63676,63719);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56737,80,90),
(60952,80,90),
(63719,80,90),
(63676,80,90);

-- Meeting Cho and Toya. The reward spells summon their personal counterparts for the farewell.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (124088,124130,124131,124132,124133);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,124088,0,31,3,63577,'Jade Forest - Summon Curious Cub 1'),
(13,1,124130,0,31,3,63577,'Jade Forest - Summon Curious Cub 2'),
(13,1,124131,0,31,3,63577,'Jade Forest - Summon Curious Cub 3'),
(13,1,124132,0,31,3,63577,'Jade Forest - Summon Curious Cub 4'),
(13,1,124133,0,31,3,63577,'Jade Forest - Summon Curious Cub 5');
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((124222,0),(124276,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(124222,0,870,1505.08,-1817.15,246.21),
(124276,0,870,1506.78,-1819.4,246.21);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,930),(5785,931));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,930,'Grookin Hill - the Flapmaster'),
(5785,931,'Dawn''s Blossom - Cho welcomes a visitor');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=930 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=931 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,930,5785,0,6,67,0,0,'Grookin Hill - the Flapmaster'),
(26,930,5785,0,8,31999,0,0,'Grookin Hill - the Flapmaster'),
(26,931,5785,0,6,469,0,0,'Dawn''s Blossom - Cho welcomes a visitor'),
(26,931,5785,0,47,29922,10,0,'Dawn''s Blossom - Cho welcomes a visitor'),
(26,931,5785,1,6,67,0,0,'Dawn''s Blossom - Cho welcomes a visitor'),
(26,931,5785,1,47,30015,10,0,'Dawn''s Blossom - Cho welcomes a visitor');

-- Creature interactions
UPDATE `creature_template` SET `HealthScalingExpansion`=4,`ScriptName`='npc_jade_kitemaster' WHERE `Entry` IN (56737);
UPDATE `creature_template` SET `HealthScalingExpansion`=4 WHERE `Entry` IN (66666);
UPDATE `creature_template` SET `minlevel`=85,`maxlevel`=85,`ScriptName`='npc_jade_kitemaster' WHERE `Entry` IN (59186);
UPDATE `creature_template` SET `ScriptName`='npc_jade_kitemaster' WHERE `Entry` IN (60952);
UPDATE `creature_template` SET `ScriptName`='npc_jade_cho_welcome' WHERE `Entry` IN (63577);
UPDATE `creature_template` SET `ScriptName`='npc_jade_cho_departure' WHERE `Entry` IN (63676);
UPDATE `creature_template` SET `ScriptName`='npc_jade_curious_cub' WHERE `Entry` IN (63601,63609);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467340 AND 467344;
DELETE FROM `creature` WHERE `guid` BETWEEN 467340 AND 467344;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467340,56737,870,909,-1,0,0,-190.516,-2595.09,1.23876,5.28838,60,0,0,0,0,''),
(467341,60952,870,930,-1,0,0,1422.46,-490.474,356.517,2.28996,60,0,0,0,0,''),
(467342,59186,870,0,-1,0,0,1499.97,-1833.45,246.283,0.612183,60,0,0,0,0,''),
(467343,63577,870,931,-1,0,0,1505.08,-1817.15,246.21,5.4,60,0,0,0,33536,''),
(467344,56348,870,931,-1,0,0,1506.78,-1819.4,246.21,2.22,60,0,0,1,33536,'');
