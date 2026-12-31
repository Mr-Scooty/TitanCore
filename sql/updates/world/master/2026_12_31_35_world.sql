-- Jade Forest - The Scouts Return and Hostile Natives
DELETE FROM `quest_template_addon` WHERE `ID` IN (29730,29731,29823,29824,29943,29968);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29730,29971,0,0,0),
(29731,29730,0,0,0),
(29823,29731,0,0,0),
(29824,29823,0,0,0),
(29943,29824,0,0,0),
(29968,29824,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_report' WHERE `ID` IN (29730,29731,29823,29824);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55646,55647,55648,56562);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55646,80,90),
(55647,80,90),
(55648,80,90),
(56562,80,90);
DELETE FROM `npc_text` WHERE `ID` IN (870040,870041,870042,870043);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870040,1,54178),
(870041,1,54180),
(870042,1,54178),
(870043,1,54179);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53020,870040),(53021,870041),(53022,870042),(53023,870043));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53020,870040),
(53021,870041),
(53022,870042),
(53023,870043);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53020,0),(53021,0),(53022,0),(53023,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53020,0,0,'Go on, Riko.',54181,1,1),
(53021,0,0,'What happened next, Kiryn?',54182,1,1),
(53022,0,0,'Go on, Riko.',54181,1,1),
(53023,0,0,'Let''s hear the rest of your report, Shokia.',54183,1,1);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,955),(5785,956));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,955,'Grookin Hill - the scouts and their prisoner'),
(5785,956,'Grookin Hill - Riko, Kiryn and Shokia report');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=955 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=956 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,955,5785,0,6,67,0,0,'Grookin Hill - the scouts and their prisoner'),
(26,955,5785,0,47,29971,74,0,'Grookin Hill - the scouts and their prisoner'),
(26,956,5785,0,6,67,0,0,'Grookin Hill - Riko, Kiryn and Shokia report'),
(26,956,5785,0,47,29971,74,0,'Grookin Hill - Riko, Kiryn and Shokia report'),
(26,956,5785,0,8,29824,0,1,'Grookin Hill - Riko, Kiryn and Shokia report');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_report_teller' WHERE `Entry` IN (55646,55647,55648);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467990 AND 467993;
DELETE FROM `creature` WHERE `guid` BETWEEN 467990 AND 467993;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467990,56562,870,955,-1,0,0,1446.07,-549.188,352.595,2.40855,60,0,0,0,0,''),
(467991,55647,870,956,-1,0,1,1447.21,-547.82,352.731,3.9968,60,0,0,0,0,''),
(467992,55648,870,956,-1,0,0,1444.61,-545.21,353.135,-2.49582,60,0,0,0,0,''),
(467993,55646,870,956,-1,0,1,1443.3,-548.747,352.787,1.85005,60,0,0,0,0,'');
INSERT INTO `creature_addon` (`guid`,`mount`,`bytes1`,`bytes2`,`emote`,`aiAnimKit`,`auras`) VALUES
(467991,0,0,2,0,0,NULL),
(467992,0,1,1,0,0,NULL),
(467993,0,1,1,0,0,NULL);
