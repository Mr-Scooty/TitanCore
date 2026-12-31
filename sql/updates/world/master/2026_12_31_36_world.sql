-- Jade Forest - Scouting Report - On the Right Track
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((104365,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(104365,0,870,800.3,-1562,63.0);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((104380,'spell_jade_kiryn_smoke_bomb'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(104380,'spell_jade_kiryn_smoke_bomb');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (104677);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,104677,0,31,3,55771,'Jade Forest - Smoke Bomb');
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55678,55679,55680,55770,55771);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55680,80,90),
(55678,80,90),
(55679,80,90),
(55770,80,90),
(55771,80,90);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,957));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,957,'The Serpent''s Heart - the young soldier''s campfire');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=957 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,957,5785,0,6,67,0,0,'The Serpent''s Heart - the young soldier''s campfire'),
(26,957,5785,0,47,29731,10,0,'The Serpent''s Heart - the young soldier''s campfire');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_kiryn_report',`VehicleId`=1796,`spell1`=104380,`unit_flags`=0 WHERE `Entry` IN (55680);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 305060 AND 305061;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(305060,210935,870,957,-1,849.932,-1944.67,61.4497,0,0,0,0,1,30,255,1,''),
(305061,210937,870,957,-1,849.932,-1944.67,61.4497,0,0,0,0,1,30,255,1,'');
