-- Jade Forest - Stay a While, and Listen and A Mile in My Shoes
DELETE FROM `quest_template_addon` WHERE `ID` IN (29879,31134,31152,31167);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(31134,31132,0,0,0),
(31152,31134,0,0,0),
(31167,31152,0,0,0),
(29879,31167,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_lesson' WHERE `ID` IN (31121,31132);
UPDATE `gameobject_template` SET `ScriptName`='go_jade_chos_teapot' WHERE `Entry` IN (212900);
DELETE FROM `scene_template` WHERE `SceneId` IN (106);
INSERT INTO `scene_template` (`SceneId`,`Flags`,`ScriptPackageID`,`ScriptName`) VALUES
(106,1,147,'scene_jade_stay_a_while');

-- Cho rides from his seat in the Cave of Words to the Circle of Bone
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (63193,63217);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(63217,80,90),
(63193,80,90);
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((123464,1));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(123464,1,870,2130.74,-474.68,392.95);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,938),(5785,939));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,938,'Cave of Words - Cho''s teapot'),
(5785,939,'Circle of Bone - Cho examines the stones');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=938 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=939 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,938,5785,0,6,67,0,0,'Cave of Words - Cho''s teapot'),
(26,938,5785,0,47,31121,10,0,'Cave of Words - Cho''s teapot'),
(26,939,5785,0,6,67,0,0,'Circle of Bone - Cho examines the stones'),
(26,939,5785,0,47,31132,74,0,'Circle of Bone - Cho examines the stones'),
(26,939,5785,0,47,31152,74,1,'Circle of Bone - Cho examines the stones'),
(26,939,5785,0,1,123464,0,1,'Circle of Bone - Cho examines the stones');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_mile_in_my_shoes' WHERE `Entry` IN (63193);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467530 AND 467530;
DELETE FROM `creature` WHERE `guid` BETWEEN 467530 AND 467530;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467530,63217,870,939,-1,0,0,2067.87,-701.141,354.565,4.15115,60,0,0,0,33536,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304970 AND 304970;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304970,212900,870,938,-1,2136.73,-480.655,393.816,0.776631,0,0,0.37863,0.925548,30,255,1,'');
