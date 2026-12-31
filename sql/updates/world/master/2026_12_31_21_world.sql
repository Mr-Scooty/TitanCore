-- Jade Forest - Finding Your Center at the Dreamer's Pavilion
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_finding_center' WHERE `ID` IN (29890);

-- Cho leaves his garden and leads the visitor to the red pagoda
UPDATE `gameobject_template` SET `ScriptName`='go_jade_potent_dream_brew' WHERE `Entry` IN (213754);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (56268,56269,64285,64492);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56268,80,90),
(56269,80,90),
(64492,80,90),
(64285,80,90);
UPDATE `scene_template` SET `ScriptName`='scene_jade_anduin_vision' WHERE `SceneId`=109 AND `ScriptPackageID`=263;

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,922),(5785,923));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,922,'Dreamer''s Pavilion - the dream brew ingredients'),
(5785,923,'Dreamer''s Pavilion - Potent Dream Brew');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=922 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=923 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,922,5785,0,6,469,0,0,'Dreamer''s Pavilion - the dream brew ingredients'),
(26,922,5785,0,8,31130,0,0,'Dreamer''s Pavilion - the dream brew ingredients'),
(26,922,5785,0,47,29890,74,1,'Dreamer''s Pavilion - the dream brew ingredients'),
(26,923,5785,0,6,469,0,0,'Dreamer''s Pavilion - Potent Dream Brew'),
(26,923,5785,0,47,29890,10,0,'Dreamer''s Pavilion - Potent Dream Brew');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_meditation',`VehicleId`=1851,`spell1`=105114,`spell2`=105115 WHERE `Entry` IN (56268);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304930 AND 304930;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304930,213754,870,923,-1,-632.432,-2366.18,23.467,0,0,0,0,1,30,255,1,'');
