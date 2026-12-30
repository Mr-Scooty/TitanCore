-- The Diamond King. Brann delivers the news in person. The public quest
-- giver takes his place once the introduction has finished.
UPDATE `creature_template` SET `minlevel`=110,`maxlevel`=110,`faction`=35,`unit_flags`=33536,`unit_flags2`=2048,`npcflag`=0 WHERE `entry` IN (113655,113847);
UPDATE `creature_template` SET `npcflag`=3,`gossip_menu_id`=20420 WHERE `entry`=113655;
UPDATE `gameobject_template` SET `ScriptName`='go_ulduar_teleportation_pad' WHERE `entry`=257872;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_diamond_king_brann' WHERE `entry` IN (113847,113655);
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN ((113655,42970));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(113655,42970);
DELETE FROM `creature` WHERE `guid` BETWEEN 461590 AND 461590 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461590,113655,0,41,7881,'0',7625,-11116,-1868,760.946,1.5708,120,0,'');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303751 AND 303751 AND `map`=0;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303751,257872,0,41,7881,'0',7622,-11116,-1865,760.947,4.7,0.71147,-0.70271,30,255,1);
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (7625,7622,7621);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,7625,'Violet Citadel - Brann''s expedition'),
(41,7622,'Violet Citadel - Ulduar Teleportation Pad'),
(41,7621,'Violet Citadel - after the vote');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (7625,7622,7621);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7625,41,0,8,40717,0,0,'Violet Citadel - Brann''s expedition'),
(26,7625,41,0,47,42970,9,0,'Violet Citadel - Brann''s expedition'),
(26,7625,41,0,48,286579,0,1,'Violet Citadel - Brann''s expedition'),
(26,7625,41,0,1,226782,0,1,'Violet Citadel - Brann''s expedition'),
(26,7622,41,0,47,42970,8,0,'Violet Citadel - Ulduar Teleportation Pad'),
(26,7622,41,0,48,286579,0,0,'Violet Citadel - Ulduar Teleportation Pad'),
(26,7621,41,0,47,40717,66,0,'Violet Citadel - after the vote'),
(26,7621,41,0,8,42970,0,1,'Violet Citadel - after the vote'),
(26,7621,41,0,48,286579,0,1,'Violet Citadel - after the vote');
DELETE FROM `instance_template` WHERE `map`=1579;
INSERT INTO `instance_template` (`map`,`parent`,`script`,`allowMount`) VALUES
(1579,0,'',0);
DELETE FROM `scenarios` WHERE `map`=1579 AND `difficulty`=12;
INSERT INTO `scenarios` (`map`,`difficulty`,`scenario_A`,`scenario_H`) VALUES
(1579,12,1125,0);
