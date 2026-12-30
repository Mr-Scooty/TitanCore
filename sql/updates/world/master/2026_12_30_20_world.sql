-- Return to Karazhan (LFG 1347). Meet the archmage and retrace his
-- first visit as Medivh's apprentice.
UPDATE `instance_template` SET `script`='instance_quest_for_the_pillars' WHERE `map`=1529;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=35,`unit_flags`=768,`unit_flags2`=2048 WHERE `entry` IN (101159,101276,101281,101285,102257);
UPDATE `creature_template` SET `unit_class`=8 WHERE `entry` IN (101159,101281,101285,102257);
UPDATE `creature_template` SET `gossip_menu_id`=19155 WHERE `entry`=101159;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=2780,`DamageModifier`=0.16,`BaseAttackTime`=2000 WHERE `entry`=112535;
DELETE FROM `creature_equip_template` WHERE `CreatureID`=101159 AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`) VALUES (101159,1,28067);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_karazhan_scenario_khadgar' WHERE `entry` IN (101159);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_karazhan_scenario_protector' WHERE `entry` IN (112535);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (112535);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(112535,98,110);
DELETE FROM `creature` WHERE `guid` BETWEEN 461606 AND 461610 AND `map`=1529;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461606,101159,1529,7969,7969,'12',0,1717.5,2280.7,49.9,3.66,120,0,''),
(461607,101276,1529,7969,7969,'12',0,1758.6,2296.15,53.72,6.18,120,0,''),
(461608,101281,1529,7969,7969,'12',0,1758.5,2298.42,53.72,6.18,120,0,''),
(461609,101285,1529,7969,7969,'12',0,1856.8,2291,93.8,3.76,120,0,''),
(461610,102257,1529,7969,7969,'12',0,1854.26,2265.62,93.83,4.2,120,0,'');
-- Fit the ward to the ballroom archway, leaving the balcony above it clear.
UPDATE `gameobject_template` SET `size`=0.2 WHERE `entry`=249386;
DELETE FROM `gameobject_template_addon` WHERE `entry`=249386;
INSERT INTO `gameobject_template_addon` (`entry`,`flags`) VALUES (249386,16);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303760 AND 303760 AND `map`=1529;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303760,249386,1529,7969,7969,'12',0,1855.27,2249.92,83.1,5.866,0.20708,-0.97832,30,255,1);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101159,101276,101281,102257);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101159,101159,65834),
(101276,101276,67409),
(101281,101281,56765),
(102257,102257,67410);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (936,939,941,948,1010,3487);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(936,101159,0),
(939,101159,0),
(941,101276,0),
(941,101281,1),
(941,101159,2),
(948,101159,0),
(3487,102257,0),
(1010,101159,0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (2320,2321,2322,2333,2334,2335,2338,2339,2340,2350,2393,2466,7293);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(2321,0,0),
(2320,1000,0),
(2322,12000,0),
(2333,0,0),
(2334,1000,0),
(2335,10600,0),
(2338,0,0),
(2339,9700,1),
(2340,17800,2),
(2350,0,0),
(2393,15000,0),
(7293,0,0),
(2466,0,0);
DELETE FROM `conversation_template` WHERE `Id` IN (936,939,941,948,1010,3487);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(936,2321,17750,''),
(939,2333,18100,''),
(941,2338,25400,''),
(948,2350,28950,''),
(3487,7293,7300,''),
(1010,2466,5150,'');
UPDATE `conversation_actors` SET `ConversationActorGuid`=CASE `ConversationActorId`
  WHEN 101276 THEN 461607 WHEN 101281 THEN 461608 WHEN 102257 THEN 461610 ELSE 461606 END,
  `ConversationActorId`=0 WHERE `ConversationId` IN (936,939,941,948,1010,3487);
