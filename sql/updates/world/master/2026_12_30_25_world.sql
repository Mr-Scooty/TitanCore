-- Author! Author! Use the same non-interactive scene flags as the
-- Council debate. The ritual itself is run by the player's Khadgar.
DELETE FROM `scene_template` WHERE `SceneId`=1473;
INSERT INTO `scene_template` (`SceneId`,`Flags`,`ScriptPackageID`,`ScriptName`) VALUES (1473,16,1748,'');
UPDATE `creature_template` SET `minlevel`=110,`maxlevel`=110,`faction`=35,`unit_flags`=33536,`unit_flags2`=18432,`unit_class`=8 WHERE `entry`=114204;
UPDATE `creature` SET `PhaseId`=7715 WHERE (`guid`=461400 AND `id`=113986) OR (`guid`=461403 AND `id`=114099);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((227167,'spell_dalaran_summon_alodi'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(227167,'spell_dalaran_summon_alodi');
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (7715);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,7715,'Dalaran - Khadgar and Modera outside the summoning');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (7715);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7715,41,0,47,44663,10,0,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,0,1,225925,0,1,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,0,1,227871,0,1,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,1,47,44182,74,0,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,1,8,44500,0,1,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,1,1,225925,0,1,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,1,1,227871,0,1,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,2,47,44184,10,0,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,2,1,225925,0,1,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,2,1,227871,0,1,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,3,28,40755,0,0,'Dalaran - Khadgar and Modera outside the summoning'),
(26,7715,41,3,1,227871,0,1,'Dalaran - Khadgar and Modera outside the summoning');
-- The nine linked lines start at 8407. Speech timings are estimates.

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (113986,114099,114204);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(113986,113986,65834),
(114099,114099,63776),
(114204,114204,73148);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (3780);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(3780,113986,0),
(3780,114204,1),
(3780,114099,2);
DELETE FROM `conversation_line_template` WHERE `Id` IN (8407,8408,8409,8411,8412,8413,8414,8415,8417);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(8407,0,0),
(8408,4600,1),
(8409,11900,0),
(8411,20600,2),
(8412,30100,1),
(8413,37700,0),
(8414,47400,1),
(8415,57600,2),
(8417,64000,1);
DELETE FROM `conversation_template` WHERE `Id` IN (3780);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(3780,8407,72000,'');
