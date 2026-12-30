-- Finding Magni (LFG 1248, Secrets of Ulduar). The first three stages
-- take the expedition through the Antechamber and up the east walk.
UPDATE `instance_template` SET `script`='instance_secrets_of_ulduar' WHERE `map`=1579;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`unit_flags`=768,`unit_flags2`=2048,`faction`=35 WHERE `entry` IN (106243,106684,106685,106691,101427,110095);
UPDATE `creature_template` SET `faction`=2879,`DamageModifier`=0.14 WHERE `entry` IN (106691,101427);
UPDATE `creature_template` SET `unit_class`=8 WHERE `entry`=101427;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`unit_flags`=33555200,`unit_flags2`=2048,`faction`=35 WHERE `entry` IN (108135,109450);
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2780,`DamageModifier`=0.13 WHERE `entry`=109462;
DELETE FROM `creature_equip_template` WHERE `CreatureID` IN (106691,101427) AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`,`ItemID2`,`ItemID3`) VALUES
(106691,1,1903,1910,25972),
(101427,1,28067,0,0);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ulduar_companion' WHERE `entry` IN (106691,101427);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ulduar_invader' WHERE `entry` IN (109462);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (106691,101427,109462);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(106691,98,110),
(101427,98,110),
(109462,98,110);
DELETE FROM `creature` WHERE `guid` BETWEEN 461591 AND 461603 AND `map`=1579;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461591,106691,1579,8161,8161,'12',0,1503,-26.2,421,0,120,0,''),
(461592,101427,1579,8161,8161,'12',0,1503,-22.6,421,0,120,0,''),
(461593,106685,1579,8161,8161,'12',0,1513,-24.4,421,3.14,120,0,''),
(461594,106243,1579,8161,8161,'12',0,1523,-31.1,421,-1.57,120,0,''),
(461595,106684,1579,8161,8161,'12',0,1526,-29.5,421,3.72,120,0,''),
(461596,106684,1579,8161,8161,'12',0,1552.3,-18.2,421,1.57,120,0,''),
(461597,106243,1579,8161,8161,'12',0,1551.2,-20.5,421,1.07,120,0,''),
(461598,106684,1579,8161,8161,'12',0,1627.7,-34.5,427.35,4.71,120,0,''),
(461599,106684,1579,8161,8161,'12',0,1646,-24.4,427.35,0,120,0,''),
(461600,106243,1579,8161,8161,'12',0,1647.7,-24.4,427.35,3.14,120,0,''),
(461601,106684,1579,8161,8161,'12',0,1668,-48.6,427.35,0.37,120,0,''),
(461602,106243,1579,8161,8161,'12',0,1666,-50.5,427.35,0.91,120,0,''),
(461603,110095,1579,8161,8161,'12',0,1673,-65,427.35,0,120,0,'');
-- The Chamber Overseer patrols the upper landing.
UPDATE `creature` SET `MovementType`=2 WHERE `guid`=461603 AND `id`=110095;
DELETE FROM `creature_addon` WHERE `guid`=461603;
INSERT INTO `creature_addon` (`guid`,`path_id`) VALUES (461603,4616030);
DELETE FROM `waypoint_data` WHERE `id`=4616030;
INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`,`delay`) VALUES
(4616030,1,1693,-70,427.35,1800),
(4616030,2,1700,-79,427.35,0),
(4616030,3,1700,-99,427.35,2500),
(4616030,4,1700,-79,427.35,0),
(4616030,5,1693,-70,427.35,0),
(4616030,6,1673,-65,427.35,0),
(4616030,7,1659,-61,427.35,3000),
(4616030,8,1673,-65,427.35,0);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101427,106685,106691);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101427,101427,65834),
(106685,106685,69571),
(106691,106691,26353);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (2782,2786);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(2782,106685,0),
(2782,106691,1),
(2782,101427,2),
(2786,106685,0),
(2786,106691,1),
(2786,101427,2);
DELETE FROM `conversation_line_template` WHERE `Id` IN (5788,5789,5794,5795,5797,5798,5811,5812,5813);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(5788,0,0),
(5789,5900,1),
(5794,11000,2),
(5795,16200,0),
(5797,25800,2),
(5798,31400,1),
(5811,0,0),
(5812,6300,1),
(5813,10600,2);
DELETE FROM `conversation_template` WHERE `Id` IN (2782,2786);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(2782,5788,36900,''),
(2786,5811,13400,'');
UPDATE `conversation_actors` SET `ConversationActorGuid`=CASE `Idx` WHEN 0 THEN 461593 WHEN 1 THEN 461591 WHEN 2 THEN 461592 END,`ConversationActorId`=0 WHERE `ConversationId` IN (2782,2786);
