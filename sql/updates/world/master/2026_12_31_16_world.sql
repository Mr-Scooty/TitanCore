-- Jade Forest - Take No Prisoners and Like Jinyu in a Barrel
UPDATE `gameobject_template` SET `ScriptName`='go_jade_sniper_rifle' WHERE `Entry` IN (209621,209691);
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((104462,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(104462,0,870,-160.0,-2930.0,103.75);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55405,55408,55410,55411,55473,55484,55485,55498,55505,55667,55702,55704,55709,55710,55711,55781,55784,55791,55793);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55405,80,90),
(55408,80,90),
(55702,80,90),
(55704,80,90),
(55781,80,90),
(55667,80,90),
(55410,80,90),
(55411,80,90),
(55473,80,90),
(55484,80,90),
(55485,80,90),
(55498,80,90),
(55505,80,90),
(55709,80,90),
(55710,80,90),
(55711,80,90),
(55784,80,90),
(55791,80,90),
(55793,80,90);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,911),(5785,912));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,911,'Scenic Overlook - Amber''s sniper rifle'),
(5785,912,'Bamboo Wilds - Shokia''s sniper rifle');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=911 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=912 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,911,5785,0,6,469,0,0,'Scenic Overlook - Amber''s sniper rifle'),
(26,911,5785,0,47,29727,10,0,'Scenic Overlook - Amber''s sniper rifle'),
(26,912,5785,0,6,67,0,0,'Bamboo Wilds - Shokia''s sniper rifle'),
(26,912,5785,0,47,29824,10,0,'Bamboo Wilds - Shokia''s sniper rifle');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_sniper_report',`VehicleId`=1777 WHERE `Entry` IN (55405);
UPDATE `creature_template` SET `ScriptName`='npc_jade_sniper_report',`VehicleId`=1803 WHERE `Entry` IN (55702);
UPDATE `creature_template` SET `ScriptName`='npc_jade_sniper_target' WHERE `Entry` IN (55410,55411,55473,55484,55485,55498,55505,55709,55710,55711,55784,55791,55793);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304910 AND 304911;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304910,209621,870,911,-1,1118.52,-543.25,413.579,2.14675,0,0,0.878816,0.477161,30,255,1,''),
(304911,209691,870,912,-1,-171.278,-2916.5,102.859,3.0439,0,0,0.998807,0.048827,30,255,1,'');
