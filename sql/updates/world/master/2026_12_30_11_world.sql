-- In the Blink of an Eye. 44663 is the post-launch quest handed out
-- after the Illidari introduction. Keep 44184 for the Council story.
-- The four faction/class routes point to 44663 in quest_template.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=44663;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,44663,0,8,44120,'In the Blink of an Eye - complete the Illidari introduction'),
(19,44663,1,8,40605,'In the Blink of an Eye - complete the Illidari introduction'),
(19,44663,2,8,44473,'In the Blink of an Eye - complete the Illidari introduction'),
(19,44663,3,8,41002,'In the Blink of an Eye - complete the Illidari introduction');
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN ((101004,44663),(113986,44184));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(101004,44663),
(113986,44184);
DELETE FROM `quest_template_addon` WHERE `ID` IN (44184);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`AllowableClasses`,`ProvidedItemCount`) VALUES
(44184,44500,0,0);
-- The two versions have identical objectives and turn-in dialogue. The
-- old reward spell is absent from 26972. The replay grants a hearthstone
-- in script only when the player no longer has the unique original.
UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID` IN (44184,44663) AND `RewardSpell`=225563;
UPDATE `quest_template` SET `RewardItem1`=143785,`RewardAmount1`=5,`RewardItem2`=0,`RewardAmount2`=0 WHERE `ID`=44184;
INSERT IGNORE INTO `quest_offer_reward` (`ID`,`Emote1`,`Emote2`,`Emote3`,`Emote4`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,`EmoteDelay4`,`RewardText`,`VerifiedBuild`)
SELECT 44663,`Emote1`,`Emote2`,`Emote3`,`Emote4`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,`EmoteDelay4`,`RewardText`,`VerifiedBuild` FROM `quest_offer_reward` WHERE `ID`=44184;

-- Pick the destination before casting. The unfiltered portal spell
-- contains two mutually exclusive teleports.
UPDATE `gameobject_template` SET `ScriptName`='go_stormwind_portal_to_dalaran' WHERE `entry`=254292;
DELETE FROM `phase_area` WHERE `AreaId`=6292 AND `PhaseId` IN (7000);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(6292,7000,'Stormwind Keep - portal to Dalaran');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=6292 AND `SourceGroup` IN (7000);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7000,6292,0,47,44663,74,0,'Stormwind Keep - portal to Dalaran'),
(26,7000,6292,1,47,40717,74,0,'Stormwind Keep - portal to Dalaran'),
(26,7000,6292,2,47,44184,74,0,'Stormwind Keep - portal to Dalaran');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303341 AND 303341 AND `map`=0;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303341,254292,0,1519,6292,'0',7000,-8401.06,330.757,147.014,5.15268,0.53563,-0.84445,30,255,1);

-- Dalaran over Deadwind Pass is a phaseable world map object. Keep the
-- floor under players even between quests or after abandoning a chapter.
UPDATE `gameobject_template` SET `ScriptName`='go_dalaran_above_karazhan' WHERE `entry`=246854;
DELETE FROM `gameobject_template_addon` WHERE `entry`=246854;
INSERT INTO `gameobject_template_addon` (`entry`,`flags`) VALUES (246854,1048608);
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (5829,7714);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,5829,'Deadwind Pass - Dalaran over Karazhan'),
(41,7714,'Deadwind Pass - Dalaran under siege');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (5829,7714);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,5829,41,0,8,44663,0,1,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,0,8,44184,0,1,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,0,27,98,3,0,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,1,47,40717,74,0,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,1,8,44184,0,1,'Deadwind Pass - Dalaran over Karazhan'),
(26,7714,41,0,47,44663,10,0,'Deadwind Pass - Dalaran under siege'),
(26,7714,41,1,47,44182,74,0,'Deadwind Pass - Dalaran under siege'),
(26,7714,41,1,8,44184,0,1,'Deadwind Pass - Dalaran under siege'),
(26,7714,41,2,8,40755,0,0,'Deadwind Pass - Dalaran under siege'),
(26,7714,41,2,8,44184,0,1,'Deadwind Pass - Dalaran under siege');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303340 AND 303340 AND `map`=0;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303340,246854,0,41,2561,'0',5829,-11088.335,-1993.403,741.034,5.60251,0.33381,-0.94264,120,255,1);

-- Khadgar waits in Runeweaver Square. Scene 1449 plays package 1728.
UPDATE `scene_template` SET `ScriptName`='scene_dalaran_teleport' WHERE `SceneId`=1449 AND `ScriptPackageID`=1728;
UPDATE `creature_template` SET `minlevel`=107,`maxlevel`=107,`faction`=35,`unit_flags`=33536,`unit_flags2`=18432,`npcflag`=3,`gossip_menu_id`=20457 WHERE `entry`=113986;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`unit_flags`=33536,`unit_flags2`=2048,`npcflag`=2 WHERE `entry`=111109;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_dalaran_khadgar' WHERE `entry` IN (113986);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_dalaran_auldbridge' WHERE `entry` IN (111109);
DELETE FROM `creature` WHERE `guid` BETWEEN 461400 AND 461400 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461400,113986,0,41,7881,'0',7714,-11112.04,-2024.969,747.54,0.91104,120,0,'');
DELETE FROM `phase_area` WHERE `AreaId`=7502 AND `PhaseId` IN (7554);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(7502,7554,'Dalaran - welcome to the Broken Isles');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=7502 AND `SourceGroup` IN (7554);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7554,7502,0,28,44663,0,0,'Dalaran - welcome to the Broken Isles'),
(26,7554,7502,1,28,44184,0,0,'Dalaran - welcome to the Broken Isles');
DELETE FROM `creature` WHERE `guid` BETWEEN 461401 AND 461401 AND `map`=1220;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461401,111109,1220,7502,7581,'0',7554,-834.046,4400.12,737.498,5.47596,120,0,'');

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (111109);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(111109,111109,71721);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (3784);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(3784,111109,0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (8433,8434);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(8433,0,0),
(8434,8350,0);
DELETE FROM `conversation_template` WHERE `Id` IN (3784);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(3784,8433,18300,'');

-- The other five members of the Council join Khadgar around the rune.
UPDATE `creature_template` SET `minlevel`=110,`maxlevel`=110,`unit_class`=8,`unit_flags`=33536,`unit_flags2`=18432,`faction`=534 WHERE `entry` BETWEEN 114098 AND 114101;
UPDATE `creature_template` SET `faction`=2784 WHERE `entry`=114099;
UPDATE `creature_template` SET `minlevel`=110,`maxlevel`=110,`unit_class`=8,`unit_flags`=33536,`unit_flags2`=2048,`faction`=35 WHERE `entry`=114102;
DELETE FROM `creature_equip_template` WHERE `CreatureID` IN (113986,114098,114099,114100,114101) AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`) VALUES
(113986,1,28067),
(114098,1,50725),
(114099,1,35781),
(114100,1,12182),
(114101,1,28456);
DELETE FROM `creature` WHERE `guid` BETWEEN 461402 AND 461406 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461402,114098,0,41,7881,'0',7714,-11104.98,-2016.135,747.456,3.9715,120,0,''),
(461403,114099,0,41,7881,'0',7714,-11110.75,-2015.321,747.456,5.18418,120,0,''),
(461404,114100,0,41,7881,'0',7714,-11106.04,-2025.715,747.456,2.23364,120,0,''),
(461405,114101,0,41,7881,'0',7714,-11114.21,-2019.222,747.456,6.10365,120,0,''),
(461406,114102,0,41,7881,'0',7714,-11102.88,-2021.653,747.456,3.10454,120,0,'');
