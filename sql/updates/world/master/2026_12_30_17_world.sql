-- Secrets of Ulduar. Bring Down the Barrier and Defeat the Demons.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2780,`DamageModifier`=0.13 WHERE `entry` IN (109499,109527);
UPDATE `creature_template` SET `unit_class`=8 WHERE `entry`=109499;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=2780,`unit_flags`=33555200,`unit_flags2`=2048 WHERE `entry`=106053;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=35,`unit_flags`=768,`unit_flags2`=2048 WHERE `entry`=106697;
DELETE FROM `gameobject_template_addon` WHERE `entry`=251599;
INSERT INTO `gameobject_template_addon` (`entry`,`flags`) VALUES (251599,16);
-- Spell 210161 uses the six-yard rotating box from the client's Beaming Eye.
DELETE FROM `spell_areatrigger` WHERE `SpellMiscId`=6734;
INSERT INTO `spell_areatrigger` (`SpellMiscId`,`AreaTriggerId`,`TimeToTargetScale`) VALUES (6734,11286,20000);
UPDATE `areatrigger_template` SET `ScriptName`='at_ulduar_beaming_gaze' WHERE `Id`=11286;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ulduar_invader' WHERE `entry` IN (109499,109527);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ulduar_beaming_eye' WHERE `entry` IN (106053);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (109499,109527,106053);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(109499,98,110),
(109527,98,110),
(106053,98,110);
DELETE FROM `creature` WHERE `guid` BETWEEN 461604 AND 461604 AND `map`=1579;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461604,106697,1579,8161,8161,'12',0,1694,-135,427.314,0.671,120,0,'');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303752 AND 303752 AND `map`=1579;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303752,251599,1579,8161,8161,'12',0,1700,-114,427.27,1.5708,0.70711,0.70711,30,255,1);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101427,106685,106691,106697,109499);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101427,101427,65834),
(106685,106685,69571),
(106691,106691,26353),
(106697,106697,71764),
(109499,109499,64719);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (2835,2836,2838);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(2835,109499,0),
(2835,106697,1),
(2836,106691,0),
(2836,101427,1),
(2836,106685,2),
(2838,109499,0),
(2838,101427,1);
DELETE FROM `conversation_line_template` WHERE `Id` IN (5870,5871,5872,5873,5874,5878,5879,5985);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(5870,0,0),
(5871,4610,1),
(5985,7450,1),
(5872,0,0),
(5873,2700,1),
(5874,7150,2),
(5878,0,0),
(5879,3050,1);
DELETE FROM `conversation_template` WHERE `Id` IN (2835,2836,2838);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(2835,5870,7650,''),
(2836,5872,11400,''),
(2838,5878,7680,'');
UPDATE `conversation_actors` SET `ConversationActorGuid`=461604,`ConversationActorId`=0 WHERE `ConversationId`=2835 AND `Idx`=1;
UPDATE `conversation_actors` SET `ConversationActorGuid`=461591+`Idx`,`ConversationActorId`=0 WHERE `ConversationId`=2836 OR (`ConversationId`=2838 AND `Idx`=1);
