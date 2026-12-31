-- Jade Forest - SI:7 reports at Pearlfin Village and the Fox Grove ambush
DELETE FROM `quest_template_addon` WHERE `ID` IN (29725,29726,29727,29733,29888,29903);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29733,29894,0,0,0),
(29725,29733,0,0,0),
(29726,29725,0,0,0),
(29727,29726,0,0,0),
(29903,29727,0,0,0),
(29888,29727,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_report' WHERE `ID` IN (29733,29725,29726,29727);

-- The wounded scouts return to camp
DELETE FROM `npc_text` WHERE `ID` IN (870030,870031,870032,870033,870034);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870030,1,53769),
(870031,1,53775),
(870032,1,53788),
(870033,1,53819),
(870034,1,53764);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53008,870030),(53009,870031),(53010,870032),(53011,870033),(53012,870034));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53008,870030),
(53009,870031),
(53010,870032),
(53011,870033),
(53012,870034);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53008,0),(53009,0),(53010,0),(53011,0),(53012,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53008,0,0,'Please, continue your report.',53770,1,1),
(53009,0,0,'Keep telling your story, Sully.',53777,1,1),
(53010,0,0,'What happened next, Little Lu?',53789,1,1),
(53011,0,0,'Let me hear the rest of your report, Agent Kearnen.',53820,1,1),
(53012,0,0,'You did well, Agent Kearnen. Now save your energy... we''ll fend them off.',53765,1,1);

-- Lost in the Woods - Rell's three attacks
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (54863,55335,55337,55338,55344,55454,55590,55620);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55335,80,90),
(55337,80,90),
(55338,80,90),
(55344,80,90),
(55454,80,90),
(55590,80,90),
(54863,80,90),
(55620,80,90);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,908),(5785,909));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,908,'Pearlfin Village - SI:7 reports'),
(5785,909,'Pearlfin Village - Admiral Taylor and Karasshi');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=908 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=909 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,908,5785,0,6,469,0,0,'Pearlfin Village - SI:7 reports'),
(26,908,5785,0,8,29894,0,0,'Pearlfin Village - SI:7 reports'),
(26,908,5785,0,8,29727,0,1,'Pearlfin Village - SI:7 reports'),
(26,909,5785,0,6,469,0,0,'Pearlfin Village - Admiral Taylor and Karasshi'),
(26,909,5785,0,8,29894,0,0,'Pearlfin Village - Admiral Taylor and Karasshi');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_report_teller' WHERE `Entry` IN (55333,55282,55284,55283);
UPDATE `creature_template` SET `ScriptName`='npc_jade_rell_report',`VehicleId`=1773,`spell1`=103693,`spell2`=103695,`spell3`=103696,`unit_flags`=0 WHERE `Entry` IN (55335);
UPDATE `creature_template` SET `ScriptName`='npc_jade_wounded_amber' WHERE `Entry` IN (55343);
UPDATE `creature_template` SET `ScriptName`='npc_jade_report_ambusher',`unit_flags`=0,`faction`=14 WHERE `Entry` IN (55344,55454);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 466900 AND 466906;
DELETE FROM `creature` WHERE `guid` BETWEEN 466900 AND 466906;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(466900,55333,870,908,-1,0,0,-156.1,-2666.4,1.24,1.5,60,0,0,0,33536,''),
(466901,55282,870,908,-1,0,0,-150.0,-2656.0,0.66,4.41,60,0,0,0,33536,''),
(466902,55284,870,908,-1,0,0,-159.6,-2671.1,1.29,1.24,60,0,0,0,33536,''),
(466903,55283,870,908,-1,0,0,-161.0,-2663.2,1.19,0.18,60,0,0,0,33536,''),
(466904,56227,870,909,-1,0,1,-159.525,-2668.99,1.38738,1.53756,60,0,0,0,33536,''),
(466905,56222,870,909,-1,0,1,-148.218,-2668.03,1.5274,2.13153,60,0,0,0,33536,''),
(466906,60970,870,909,-1,0,0,-153.919,-2662.66,0.969719,3.05732,60,0,0,0,33536,'');
INSERT INTO `creature_addon` (`guid`,`mount`,`bytes1`,`bytes2`,`emote`,`aiAnimKit`,`auras`) VALUES
(466900,0,8,1,0,0,NULL);
