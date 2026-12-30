-- The Fallen Lion. Both normal and boosted characters report to Genn.
DELETE FROM `quest_template_addon` WHERE `ID`=40517;
INSERT INTO `quest_template_addon` (`ID`,`SourceSpellID`,`ProvidedItemCount`,`AllowableClasses`) VALUES
(40517,197678,1,2047);
UPDATE `quest_objectives` SET `Flags`=`Flags`|4 WHERE `QuestID`=40517 AND `ID`=281187;
UPDATE `quest_objectives` SET `Flags`=`Flags`&~2 WHERE `QuestID`=40517 AND `ID`=280850;
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN ((100395,40517));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(100395,40517);

-- The gryphon on deck is a spell-click target. Spell 200569 creates
-- a private trio at the positions of the corresponding mounts.
UPDATE `creature_template` SET `npcflag`=16777216,`unit_flags`=33024,`unit_flags2`=2048 WHERE `entry`=100696;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`unit_flags`=32768,`unit_flags2`=2048 WHERE `entry` IN (101677,101816,101819,101820,101822);
UPDATE `creature_template` SET `VehicleId`=4511,`InhabitType`=7,`speed_run`=2 WHERE `entry`=101677;
UPDATE `creature_template` SET `VehicleId`=4549,`InhabitType`=7,`speed_run`=2,`unit_flags`=33024 WHERE `entry`=101816;
UPDATE `creature_template` SET `VehicleId`=4550,`InhabitType`=7,`speed_run`=2,`unit_flags`=33024 WHERE `entry`=101819;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=100696;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(100696,200569,3,0);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=19 AND `SourceEntry`=40517) OR (`SourceTypeOrReferenceId`=18 AND `SourceGroup`=100696 AND `SourceEntry`=200569) OR (`SourceTypeOrReferenceId`=13 AND `SourceEntry`=200569);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(19,0,40517,0,8,42740,0,0,'The Fallen Lion - The Battle for Broken Shore rewarded'),
(19,0,40517,1,8,43806,0,0,'The Fallen Lion - boosted Broken Shore rewarded'),
(18,100696,200569,0,9,40517,0,0,'Gilnean Gryphon - The Fallen Lion in progress'),
(18,100696,200569,0,1,200569,0,1,'Gilnean Gryphon - not already flying'),
(13,1,200569,0,31,3,100696,0,'Summon Fly-In Creatures - player mount'),
(13,2,200569,0,31,3,101709,0,'Summon Fly-In Creatures - Tess'),
(13,4,200569,0,31,3,101818,0,'Summon Fly-In Creatures - Lorna');
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_fallen_lion_gryphon' WHERE `entry` IN (101677,101816,101819);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (100395,101820,101822);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(100395,100395,62093),
(101820,101820,53598),
(101822,101822,34520);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (782,1076,1077);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(1077,101820,0),
(1077,101822,1),
(782,100395,0),
(1076,101820,0),
(1076,101822,1);
DELETE FROM `conversation_line_template` WHERE `Id` IN (1853,2643,2644,2645,2650,2651,3947,6470);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(2650,0,0),
(2651,3700,1),
(1853,0,0),
(3947,9800,0),
(2643,0,0),
(2644,6300,1),
(2645,11250,0),
(6470,16500,1);
DELETE FROM `conversation_template` WHERE `Id` IN (782,1076,1077);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(1077,2650,5850,''),
(782,1853,14600,''),
(1076,2643,16500,'');
