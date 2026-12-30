-- Finding Magni. Both halves of the sigil door open together. The inner
-- door and upper floor start open, as in the client view of the chamber.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=35,`unit_flags`=33555200,`unit_flags2`=2048 WHERE `entry`=109529;
UPDATE `gameobject_template` SET `ScriptName`='go_diamond_king_karazhan' WHERE `entry`=258721;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ulduar_companion' WHERE `entry` IN (106697);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303753 AND 303759 AND `map`=1579;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303753,194767,1579,8161,8161,'12',0,1632.02,-182.921,427.668,0,0,1,30,255,1),
(303754,194911,1579,8161,8161,'12',0,1632.02,-182.921,408.422,3.14159,1,0,30,255,1),
(303755,194253,1579,8161,8161,'12',0,1631.91,-246.497,417.321,0,0,1,30,255,1),
(303756,194910,1579,8161,8161,'12',0,1632.05,-266.149,438.561,0,0,1,30,255,1),
(303757,194715,1579,8161,8161,'12',0,1632.05,-307.654,417.321,0,0,1,30,255,1),
(303758,194716,1579,8161,8161,'12',0,1632.25,-307.548,416.264,0,0,1,30,255,1),
(303759,194148,1579,8161,8161,'12',0,1632.05,-307.654,417.321,0,0,1,30,255,1);
UPDATE `gameobject` SET `state`=0 WHERE `guid` IN (303756,303757) AND `map`=1579;

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (101427,106691,106697,109529);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(101427,101427,65834),
(106691,106691,26353),
(106697,106697,71764),
(109529,109529,28641);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (2839,2840);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(2839,106691,0),
(2839,106697,1),
(2839,101427,2),
(2840,106691,0),
(2840,106697,1),
(2840,109529,2),
(2840,101427,3);
DELETE FROM `conversation_line_template` WHERE `Id` IN (5881,5882,5884,5885,5886,5887,5888,5889,5890,5891,5892,5895,5896,5897,5898,5899,5900,5901,5902,5903,5904,5986,5987,6062,6738);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(5881,0,0),
(5882,7550,1),
(5884,15800,1),
(5886,25300,2),
(5885,30800,0),
(5887,37150,1),
(5888,44800,0),
(5889,47600,1),
(5890,0,0),
(5986,4150,0),
(5891,5450,1),
(5892,13400,2),
(5987,29400,2),
(5895,31900,1),
(5896,45100,1),
(5897,55500,3),
(5898,62000,1),
(6062,71500,3),
(5899,79600,1),
(5900,90300,3),
(6738,103100,3),
(5901,109800,0),
(5902,115800,1),
(5903,124500,0),
(5904,131900,1);
DELETE FROM `conversation_template` WHERE `Id` IN (2839,2840);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(2839,5881,51400,''),
(2840,5890,137900,'');
-- Both brothers and Khadgar are the actual escort NPCs. Algalon's echo
-- appears during the last conversation.
UPDATE `conversation_actors` SET `ConversationActorGuid`=CASE `Idx` WHEN 0 THEN 461591 WHEN 1 THEN 461604 ELSE 461592 END,`ConversationActorId`=0 WHERE `ConversationId`=2839 OR (`ConversationId`=2840 AND `Idx`<>2);
