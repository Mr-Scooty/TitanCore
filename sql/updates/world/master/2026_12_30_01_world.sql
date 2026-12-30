-- Alliance, The Battle for Broken Shore. MapDifficulty 3240, TaxiPath 5698.
-- Keep the Horde scenario separate on this shared map.
DELETE FROM `instance_template` WHERE `map`=1460;
INSERT INTO `instance_template` (`map`,`parent`,`script`,`allowMount`) VALUES
(1460,0,'instance_broken_shore',1);
DELETE FROM `scenarios` WHERE `map`=1460 AND `difficulty`=12;
INSERT INTO `scenarios` (`map`,`difficulty`,`scenario_A`,`scenario_H`) VALUES
(1460,12,786,1189);
DELETE FROM `lfg_dungeon_template` WHERE `dungeonId`=908;
INSERT INTO `lfg_dungeon_template` (`dungeonId`,`name`,`position_x`,`position_y`,`position_z`,`orientation`) VALUES
(908,'The Battle for Broken Shore',2.39286,1.69455,5.20573,3.15592);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_legion_captain_angelica' WHERE `entry` IN (108920);
UPDATE `scene_template` SET `ScriptName`='scene_legion_leave_stormwind' WHERE `SceneId`=1335 AND `ScriptPackageID`=1661;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100 WHERE `entry` IN (101084,101086);

-- The wreck at the Alliance landing point (spell 199358).
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303200 AND 303200 AND `map`=1460;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303200,251604,1460,7534,8290,'12',0,440.495,2024.94,-0.81004,5.18363,0.5225,-0.85264,30,255,1);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101084,101086);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101084,101084,70770),
(101086,101086,70771);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (923,924,925);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(923,101084,0),
(923,101086,1),
(924,101084,0),
(924,101086,1),
(925,101084,0),
(925,101086,1);
DELETE FROM `conversation_line_template` WHERE `Id` IN (2290,2291,2293,2294,2295,2296,2297);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(2290,0,0),
(2291,3561,1),
(2293,0,0),
(2294,3790,1),
(2297,0,0),
(2295,22536,0),
(2296,25152,1);
DELETE FROM `conversation_template` WHERE `Id` IN (923,924,925);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(923,2290,8883,''),
(924,2293,7401,''),
(925,2297,31641,'');

-- Tomb of Sargeras VFX (217717).
DELETE FROM `scene_template` WHERE `SceneId`=1340;
INSERT INTO `scene_template` (`SceneId`,`Flags`,`ScriptPackageID`,`ScriptName`) VALUES
(1340,52,1666,'');

-- Planks 251601-251603 on the wreck are placed by the client.
DELETE FROM `phase_area` WHERE `AreaId`=7534 AND `PhaseId` IN (6902);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(7534,6902,'Broken Shore - Landing planks');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=7534 AND `SourceGroup` IN (6902);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,6902,7534,0,47,42740,10,0,'Broken Shore - Landing planks'),
(26,6902,7534,1,47,43806,10,0,'Broken Shore - Landing planks');
