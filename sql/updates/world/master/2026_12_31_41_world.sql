-- Jade Forest - Boom Goes the Doonamite! - defend Grookin Hill

-- Dawn's Blossom follows both Nazgrim's and Rivett's chains
UPDATE `quest_template_addon` SET `ExclusiveGroup`=-29966 WHERE `ID` IN (29966,29967);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_doonamite' WHERE `ID` IN (29967);
DELETE FROM `npc_text` WHERE `ID` IN (870069);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`,`Probability1`,`BroadcastTextID1`,`Probability2`,`BroadcastTextID2`,`Probability3`,`BroadcastTextID3`) VALUES
(870069,0.25,55249,0.25,55248,0.25,55244,0.25,55246);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53028,870069));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53028,870069);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53028,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53028,0,0,'Okay, Rivett. I''m ready!',55250,1,1);

-- Rivett hands bombs to the player. Shokia covers the flanks.
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (56525,56570,56594,56603,56638,56639,56643,56644,56645);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56525,80,90),
(56570,80,90),
(56603,80,90),
(56639,80,90),
(56643,80,90),
(56644,80,90),
(56645,80,90),
(56594,80,90),
(56638,80,90);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((106321,'spell_jade_skat_shooting'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(106321,'spell_jade_skat_shooting');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((106323,'spell_jade_throw_methane'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(106323,'spell_jade_throw_methane');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((106416,'spell_jade_methane_cloud'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(106416,'spell_jade_methane_cloud');
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((106321,0),(106411,0),(106478,0),(106520,0),(106529,0),(106541,0),(106542,0),(106543,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(106321,0,870,1370,-574.7,339.05),
(106411,0,870,1370.96,-571.36,339.05),
(106520,0,870,1366.31,-558.08,343.75),
(106478,0,870,1370,-647,334.0),
(106529,0,870,1358,-647,335.3),
(106541,0,870,1358,-634,336.75),
(106542,0,870,1370,-634,336.95),
(106543,0,870,1385,-634,335.15);

-- Grookin Dookers supply the methane grenades
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (56521,56530);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56521,80,90),
(56530,80,90);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (106306);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,106306,0,31,3,41200,'Jade Forest - Thow Poop');

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,965),(5785,966));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,965,'Grookin Hill - speak to Rivett to start or retry'),
(5785,966,'Grookin Hill - the makeshift laboratory');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=965 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=966 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,965,5785,0,6,67,0,0,'Grookin Hill - speak to Rivett to start or retry'),
(26,965,5785,0,47,29967,10,0,'Grookin Hill - speak to Rivett to start or retry'),
(26,965,5785,0,1,106321,1,1,'Grookin Hill - speak to Rivett to start or retry'),
(26,966,5785,0,6,67,0,0,'Grookin Hill - the makeshift laboratory'),
(26,966,5785,0,47,29967,10,0,'Grookin Hill - the makeshift laboratory');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_rivett_defense',`npcflag`=3 WHERE `Entry` IN (56525);
UPDATE `creature_template` SET `ScriptName`='npc_jade_skat_shooting',`VehicleId`=1897,`spell1`=106323 WHERE `Entry` IN (56570);
UPDATE `creature_template` SET `ScriptName`='npc_jade_jinyu_tactician' WHERE `Entry` IN (56603,56639,56643,56644,56645);
UPDATE `creature_template` SET `ScriptName`='npc_jade_outhouse',`VehicleId`=1895,`unit_flags`=33555200 WHERE `Entry` IN (56521);
UPDATE `creature_template` SET `unit_flags`=33536 WHERE `Entry` IN (56530);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 468070 AND 468071;
DELETE FROM `creature` WHERE `guid` BETWEEN 468070 AND 468071;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(468070,56525,870,965,-1,0,0,1371.75,-568.136,339.043,3.89792,60,0,0,0,33536,''),
(468071,41200,870,966,-1,0,0,1370.57,-572.615,339.76,0,60,0,0,0,33555200,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 305150 AND 305159;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(305150,209906,870,965,-1,1371.48,-567.524,339.042,3.76991,0,0,0.951057,-0.309016,30,255,1,''),
(305151,209905,870,966,-1,1369.58,-572.592,338.861,4.41568,0,0,0.803858,-0.594822,30,255,1,''),
(305152,209908,870,966,-1,1370.39,-572.743,339.741,0,0,0,0,1,30,255,1,''),
(305153,209909,870,966,-1,1369.61,-572.653,339.757,5.8294,0,0,0.224951,-0.97437,30,255,1,''),
(305154,209911,870,966,-1,1370.38,-572.757,339.801,0,0,0,0,1,30,255,1,''),
(305155,209912,870,966,-1,1368.8,-572.101,339.685,0,0,0,0,1,30,255,1,''),
(305156,209912,870,966,-1,1368.75,-572.634,339.705,5.16618,0,0,0.529917,-0.84805,30,255,1,''),
(305157,209912,870,966,-1,1368.95,-572.424,339.705,2.32129,0,0,0.91706,0.398748,30,255,1,''),
(305158,209917,870,966,-1,1370.41,-572.674,339.042,0,0,0,0,1,30,255,1,''),
(305159,209910,870,966,-1,1370.39,-572.747,340.024,0,0,0,0,1,30,255,1,'');
