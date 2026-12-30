-- The Legion reaches Karazhan. The marks flank the ballroom arch.
-- Only the mark on the player's right can be channeled.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=35,`unit_flags`=33555200,`unit_flags2`=2048 WHERE `entry` IN (101328,101413,102258,103892,103905);
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=35,`unit_flags`=768,`unit_flags2`=2048 WHERE `entry`=101407;
UPDATE `creature_template` SET `faction`=2780 WHERE `entry` IN (101328,102258,103892,103905);
UPDATE `gameobject_template` SET `ScriptName`='go_guardians_arcanum' WHERE `entry`=246020;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_mark_of_the_kirin_tor' WHERE `entry` IN (101407);
DELETE FROM `creature` WHERE `guid` BETWEEN 461611 AND 461614 AND `map`=1529;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461611,102258,1529,7969,7969,'12',0,1781.5,2294.7,66.8,6.17,120,0,''),
(461612,101407,1529,7969,7969,'12',0,1853.65,2253.64,79.99,2.725,120,0,''),
(461613,101407,1529,7969,7969,'12',0,1851,2247.32,79.98,2.725,120,0,''),
(461614,101328,1529,7969,7969,'12',0,1881,2284,92.18,4.23,120,0,'');
UPDATE `creature` SET `modelid`=68028 WHERE `guid` IN (461612,461613) AND `id`=101407;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303761 AND 303761 AND `map`=1529;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303761,246020,1529,7969,7969,'12',0,1869,2266,93.58,3.02,0.99815,0.06076,30,255,1);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101159,102258);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101159,101159,65834),
(102258,102258,65330);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (1242,3489);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(1242,101159,0),
(3489,102258,0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (2937,7296);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(2937,0,0),
(7296,0,0);
DELETE FROM `conversation_template` WHERE `Id` IN (1242,3489);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(1242,2937,9800,''),
(3489,7296,6250,'');
UPDATE `conversation_actors` SET `ConversationActorGuid`=IF(`ConversationId`=1242,461606,461611),
 `ConversationActorId`=0 WHERE `ConversationId` IN (1242,3489);
