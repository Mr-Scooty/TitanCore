-- Jade Forest - Captain Doren and the capture of the airstrip
DELETE FROM `quest_template_addon` WHERE `ID` IN (29815,29821);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29815,31999,0,0,0),
(29821,31999,0,0,1);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_darkness_within' WHERE `ID` IN (31779);

-- The advance guard relocates when the flag is raised
UPDATE `conditions` SET `ConditionValue1`=31779 WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=874 AND `SourceEntry`=5785 AND `ConditionTypeOrReference`=8 AND `NegativeCondition`=1 AND `ConditionValue1`=31999;
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55172,55180,55522,55523,66052,66682);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(66052,80,90),
(55172,80,90),
(55180,80,90),
(55522,80,90),
(55523,80,90),
(66682,80,90);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,885),(5785,886),(5785,887),(5785,888));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,885,'The Darkness Within - Den of Defiance'),
(5785,886,'Nazgrim''s Command - captured airstrip'),
(5785,887,'The Darkness Within - flagpole'),
(5785,888,'Nazgrim''s Command - Hellscream''s Vanguard');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=885 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=886 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=887 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=888 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,885,5785,0,6,67,0,0,'The Darkness Within - Den of Defiance'),
(26,885,5785,0,47,31779,10,0,'The Darkness Within - Den of Defiance'),
(26,885,5785,0,48,269223,0,1,'The Darkness Within - Den of Defiance'),
(26,886,5785,0,6,67,0,0,'Nazgrim''s Command - captured airstrip'),
(26,886,5785,0,8,31779,0,0,'Nazgrim''s Command - captured airstrip'),
(26,887,5785,0,6,67,0,0,'The Darkness Within - flagpole'),
(26,887,5785,0,47,31779,74,0,'The Darkness Within - flagpole'),
(26,888,5785,0,6,67,0,0,'Nazgrim''s Command - Hellscream''s Vanguard'),
(26,888,5785,0,8,31779,0,0,'Nazgrim''s Command - Hellscream''s Vanguard'),
(26,888,5785,0,8,29935,0,1,'Nazgrim''s Command - Hellscream''s Vanguard');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_captain_doren' WHERE `Entry` IN (66052);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 466350 AND 466355;
DELETE FROM `creature` WHERE `guid` BETWEEN 466350 AND 466355;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(466350,66052,870,885,-1,0,1,2551.12,-347.25,343.692,0.450298,30,0,0,0,0,''),
(466351,55172,870,886,-1,0,1,2491.28,-532.311,344.042,3.92573,60,0,0,0,33536,''),
(466352,55180,870,888,-1,0,1,2496.17,-514.666,343.39,3.04447,60,0,0,0,33536,''),
(466353,55521,870,888,-1,0,1,2501.23,-510.218,341.124,6.07773,60,0,0,0,33536,''),
(466354,55523,870,888,-1,0,1,2496.41,-533.248,344.026,4.76453,60,0,0,0,33536,''),
(466355,55522,870,888,-1,0,1,2493.8,-532.827,344.041,3.92258,60,0,0,0,33536,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304650 AND 304656;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304650,215845,870,876,-1,2522.69,-473.568,346.773,3.29641,0,0,0.997005,-0.077331,30,255,1,''),
(304651,215844,870,887,-1,2522.7,-473.566,341.124,2.99459,0,0,0.9973,0.073435,30,255,1,''),
(304652,215843,870,886,-1,2522.69,-473.568,346.773,3.29641,0,0,0.997005,-0.077331,30,255,1,''),
(304653,215850,870,886,-1,2612.64,-599.96,326.882,6.22248,0,0,0.030348,-0.999539,30,255,1,''),
(304654,215849,870,886,-1,2577.83,-491.41,368.649,3.53501,0,0,0.980715,-0.195443,30,255,1,''),
(304655,215849,870,886,-1,2581.38,-480.017,358.984,1.93522,0,0,0.823532,0.567269,30,255,1,''),
(304656,215849,870,886,-1,2587.9,-497.274,359.152,5.1514,0,0,0.53617,-0.84411,30,255,1,'');
