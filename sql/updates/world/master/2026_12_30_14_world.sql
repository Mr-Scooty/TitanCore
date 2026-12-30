-- Calling of the Council. Use a personal guide on the stairs and a
-- stationary speaker inside so that the conversation survives a relog.
UPDATE `creature_template` SET `minlevel`=107,`maxlevel`=107,`faction`=35,`unit_flags`=33536,`unit_flags2`=18432,`npcflag`=1,`gossip_menu_id`=19165 WHERE `entry` IN (101425,101426,113637);
UPDATE `creature_template` SET `gossip_menu_id`=19170 WHERE `entry`=101426;
UPDATE `creature_template` SET `npcflag`=2,`gossip_menu_id`=0 WHERE `entry`=113637;
UPDATE `creature_template` SET `minlevel`=110,`maxlevel`=110,`unit_class`=8,`unit_flags`=33536,`unit_flags2`=18432,`faction`=534 WHERE `entry` BETWEEN 101449 AND 101453;
UPDATE `creature_template` SET `faction`=2784 WHERE `entry`=101452;
DELETE FROM `creature_equip_template` WHERE `CreatureID` IN (101425,101426,113637,101449,101450,101451,101452,101453) AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`) VALUES
(101425,1,28067),
(101426,1,28067),
(113637,1,28067),
(101449,1,2177),
(101450,1,50725),
(101451,1,12182),
(101452,1,35781),
(101453,1,28456);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_council_khadgar' WHERE `entry` IN (101425,101426);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_council_jaina' WHERE `entry` IN (101449);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((227740,'spell_calling_of_the_council'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(227740,'spell_calling_of_the_council');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=199896 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,199896,31,3,101425,'Summon Archmage Khadgar at his place outside the Citadel');
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (7555,7561,7558,7552,7621);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,7555,'Violet Citadel - Khadgar outside'),
(41,7561,'Violet Citadel - Khadgar addresses the Council'),
(41,7558,'Violet Citadel - Lady Jaina Proudmoore'),
(41,7552,'Violet Citadel - Council of Six'),
(41,7621,'Violet Citadel - after the vote');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (7555,7561,7558,7552,7621);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7555,41,0,47,40717,8,0,'Violet Citadel - Khadgar outside'),
(26,7555,41,0,48,281121,0,1,'Violet Citadel - Khadgar outside'),
(26,7561,41,0,47,40717,8,0,'Violet Citadel - Khadgar addresses the Council'),
(26,7561,41,0,48,281121,0,0,'Violet Citadel - Khadgar addresses the Council'),
(26,7561,41,0,1,199896,1,1,'Violet Citadel - Khadgar addresses the Council'),
(26,7558,41,0,47,40717,8,0,'Violet Citadel - Lady Jaina Proudmoore'),
(26,7558,41,0,1,227740,0,1,'Violet Citadel - Lady Jaina Proudmoore'),
(26,7552,41,0,47,40717,74,0,'Violet Citadel - Council of Six'),
(26,7552,41,0,8,40755,0,1,'Violet Citadel - Council of Six'),
(26,7621,41,0,47,40717,66,0,'Violet Citadel - after the vote'),
(26,7621,41,0,8,42970,0,1,'Violet Citadel - after the vote'),
(26,7621,41,0,48,286580,0,1,'Violet Citadel - after the vote');
DELETE FROM `creature` WHERE `guid` BETWEEN 461581 AND 461588 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461581,101425,0,41,7881,'0',7555,-11087,-1872,760.357,0.4,120,0,''),
(461582,101426,0,41,7881,'0',7561,-11116,-1866,760.947,1.406,120,0,''),
(461583,101449,0,41,7881,'0',7558,-11115,-1860,760.947,4.546,120,0,''),
(461584,113637,0,41,7881,'0',7621,-11115,-1860,760.947,4.546,120,0,''),
(461585,101450,0,41,7881,'0',7552,-11120.33,-1862.332,760.949,5.54263,120,0,''),
(461586,101451,0,41,7881,'0',7552,-11117.97,-1860.01,760.949,5.21285,120,0,''),
(461587,101452,0,41,7881,'0',7552,-11112.22,-1861.012,760.949,4.33651,120,0,''),
(461588,101453,0,41,7881,'0',7552,-11110.5,-1863.79,760.949,3.61452,120,0,'');

-- Conversation 1006 has faction alternatives at the same start times.
-- For the vote the speakers in order are Khadgar, Jaina, Karlain,
-- Vargoth, Ansirem and Modera. Line 2501 is the pause for Jaina's exit.

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101426,101449,101450,101451,101452,101453);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101426,101426,65834),
(101449,101449,47713),
(101450,101450,67195),
(101451,101451,67193),
(101452,101452,63776),
(101453,101453,67196);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (1006,1011);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(1006,101426,0),
(1011,101426,0),
(1011,101449,1),
(1011,101450,2),
(1011,101453,3),
(1011,101451,4),
(1011,101452,5);
DELETE FROM `conversation_line_template` WHERE `Id` IN (2455,2456,2457,2469,2470,2475,2476,2477,2478,2479,2481,2482,2483,2484,2485,2486,2487,2488,2490,2491,2492,2500,2501,8171,8172,8173);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(2455,0,0),
(2456,6850,0),
(2457,6850,0),
(8171,14050,0),
(8172,14050,0),
(8173,20550,0),
(2469,0,0),
(2470,4350,1),
(2475,11350,0),
(2476,20750,1),
(2477,23400,0),
(2479,26850,1),
(2478,36300,0),
(2481,41100,1),
(2482,52000,0),
(2483,59600,2),
(2484,61100,3),
(2485,62800,1),
(2486,64150,4),
(2487,65750,5),
(2488,68000,0),
(2490,74500,5),
(2491,79500,1),
(2501,88100,1),
(2492,90600,0),
(2500,99600,0);
DELETE FROM `conversation_template` WHERE `Id` IN (1006,1011);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(1006,2455,25050,''),
(1011,2469,101100,'');
UPDATE `conversation_template` SET `ScriptName`='conversation_khadgar_stairs' WHERE `Id`=1006;
-- Bind the static speakers to the people in the room. Jaina is personal.
UPDATE `conversation_actors` SET `ConversationActorGuid`=CASE `Idx` WHEN 0 THEN 461582 WHEN 2 THEN 461585 WHEN 3 THEN 461588 WHEN 4 THEN 461586 WHEN 5 THEN 461587 END,`ConversationActorId`=0 WHERE `ConversationId`=1011 AND `Idx` IN (0,2,3,4,5);
