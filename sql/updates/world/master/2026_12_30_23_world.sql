-- Khadgar's scrying orb finds the book on the table at the quest POI.
-- Restore the quest-only drop so the normal chest, bag and quest item
-- checks also govern the last two scenario criteria.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=35,`unit_flags`=33555200,`unit_flags2`=2048,`InhabitType`=4 WHERE `entry`=101474;
UPDATE `gameobject_template` SET `ScriptName`='go_notable_antiquities' WHERE `entry`=253980;
UPDATE `gameobject_template` SET `ScriptName`='go_library_dalaran_portal' WHERE `entry`=254004;
DELETE FROM `gameobject_loot_template` WHERE `Entry`=68488 AND `Item`=140635;
INSERT INTO `gameobject_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`MinCount`,`MaxCount`,`Comment`)
VALUES (68488,140635,100,1,1,1,'Notable Antiquities of Ancient Azeroth');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303762 AND 303762 AND `map`=1529;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303762,253980,1529,7969,7969,'12',0,1641,2336,233.4,2,0.84147,0.5403,30,255,1);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101628,102258);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101628,101628,65834),
(102258,102258,65330);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (3479,3498,3499,3500,3501,3502);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(3498,102258,0),
(3499,101628,0),
(3500,101628,0),
(3502,101628,0),
(3479,102258,0),
(3501,101628,0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (7271,7330,7338,7339,7709,7710,7711,7712,7713);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(7330,0,0),
(7338,0,0),
(7339,6900,0),
(7709,0,0),
(7710,14700,0),
(7713,0,0),
(7271,0,0),
(7711,0,0),
(7712,15750,0);
DELETE FROM `conversation_template` WHERE `Id` IN (3479,3498,3499,3500,3501,3502);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(3498,7330,7250,''),
(3499,7338,12400,''),
(3500,7709,18700,''),
(3502,7713,4500,''),
(3479,7271,6300,''),
(3501,7711,22300,'');
UPDATE `conversation_actors` SET `ConversationActorGuid`=461615, `ConversationActorId`=0 WHERE `ConversationId` IN (3499,3500,3501,3502);
-- The final portal returns to the Council chamber above Deadwind Pass.
-- The invasion has started and Modera now guards the book.
UPDATE `creature_template` SET `minlevel`=107,`maxlevel`=107,`faction`=35,`npcflag`=2,`unit_class`=8,`unit_flags`=33536,`unit_flags2`=18432 WHERE `entry`=113836;
DELETE FROM `creature_equip_template` WHERE `CreatureID`=113836 AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`) VALUES (113836,1,35781);
DELETE FROM `spell_area` WHERE `spell`=184190 AND `area`=7881 AND `quest_start`=40755;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`) VALUES (184190,7881,40755,2);
DELETE FROM `creature` WHERE `guid` BETWEEN 461616 AND 461616 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461616,113836,0,41,7881,'0',7624,-11128,-1863,761.218,6.22,120,0,'');
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (7552,7624,7714);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,7552,'Violet Citadel - Council of Six'),
(41,7624,'Violet Citadel - Modera receives the tome'),
(41,7714,'Deadwind Pass - invasion of Dalaran');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (7552,7624,7714);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7552,41,0,47,40717,74,0,'Violet Citadel - Council of Six'),
(26,7552,41,0,47,40755,66,1,'Violet Citadel - Council of Six'),
(26,7624,41,0,28,40755,0,0,'Violet Citadel - Modera receives the tome'),
(26,7714,41,0,47,44663,10,0,'Deadwind Pass - invasion of Dalaran'),
(26,7714,41,0,1,225925,0,1,'Deadwind Pass - invasion of Dalaran'),
(26,7714,41,1,47,44182,74,0,'Deadwind Pass - invasion of Dalaran'),
(26,7714,41,1,8,44500,0,1,'Deadwind Pass - invasion of Dalaran'),
(26,7714,41,1,1,225925,0,1,'Deadwind Pass - invasion of Dalaran'),
(26,7714,41,2,47,44184,10,0,'Deadwind Pass - invasion of Dalaran'),
(26,7714,41,2,1,225925,0,1,'Deadwind Pass - invasion of Dalaran'),
(26,7714,41,3,28,40755,0,0,'Deadwind Pass - invasion of Dalaran');
