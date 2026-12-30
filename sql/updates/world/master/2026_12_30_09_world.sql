-- Stormwind Keep, during The Fallen Lion. Leave the rest of the city
-- in its normal phase, including the player's return route to the ship.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=169 AND `SourceEntry`=1519 AND `ElseGroup` IN (2,3) AND `ConditionTypeOrReference`=23 AND `ConditionValue1`=6292;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(26,169,1519,2,23,6292,1,'Stormwind - outside the royal funeral'),
(26,169,1519,3,23,6292,1,'Stormwind - outside the royal funeral');
DELETE FROM `phase_area` WHERE `AreaId`=6292 AND `PhaseId` IN (5513,6481,7510);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(6292,5513,'Stormwind Keep - the royal funeral'),
(6292,6481,'Stormwind Keep - Jaina before leaving the council'),
(6292,7510,'Stormwind Keep - Illidari delegation');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=6292 AND `SourceGroup` IN (5513,6481,7510);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,5513,6292,0,47,42740,66,0,'Stormwind Keep - the royal funeral'),
(26,5513,6292,0,8,40593,0,1,'Stormwind Keep - the royal funeral'),
(26,5513,6292,0,48,285798,0,1,'Stormwind Keep - the royal funeral'),
(26,5513,6292,1,47,43806,66,0,'Stormwind Keep - the royal funeral'),
(26,5513,6292,1,8,40593,0,1,'Stormwind Keep - the royal funeral'),
(26,5513,6292,1,48,285798,0,1,'Stormwind Keep - the royal funeral'),
(26,6481,6292,0,47,42740,66,0,'Stormwind Keep - Jaina before leaving the council'),
(26,6481,6292,0,8,40593,0,1,'Stormwind Keep - Jaina before leaving the council'),
(26,6481,6292,0,48,285798,0,1,'Stormwind Keep - Jaina before leaving the council'),
(26,6481,6292,0,47,40517,66,1,'Stormwind Keep - Jaina before leaving the council'),
(26,6481,6292,1,47,43806,66,0,'Stormwind Keep - Jaina before leaving the council'),
(26,6481,6292,1,8,40593,0,1,'Stormwind Keep - Jaina before leaving the council'),
(26,6481,6292,1,48,285798,0,1,'Stormwind Keep - Jaina before leaving the council'),
(26,6481,6292,1,47,40517,66,1,'Stormwind Keep - Jaina before leaving the council'),
(26,7510,6292,0,8,40517,0,0,'Stormwind Keep - Illidari delegation'),
(26,7510,6292,0,1,200891,0,1,'Stormwind Keep - Illidari delegation'),
(26,7510,6292,0,8,40593,0,1,'Stormwind Keep - Illidari delegation'),
(26,7510,6292,0,48,285798,0,1,'Stormwind Keep - Illidari delegation');

-- The honor guard, the Alliance leaders, the letter and Jace's arrival.
UPDATE `creature_template` SET `minlevel`=113,`maxlevel`=113,`unit_flags`=33536,`unit_flags2`=2048,`faction`=2784 WHERE `entry` IN (100428,100429,100454,100456,100457,100458,100460,100978,100979);
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`unit_flags`=32768,`unit_flags2`=2048,`faction`=2784 WHERE `entry` IN (100449,100675,100754,101858,111600);
UPDATE `creature_template` SET `npcflag`=3,`gossip_menu_id`=19075 WHERE `entry`=100429;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_fallen_lion_anduin' WHERE `entry` IN (100429);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_fallen_lion_jace' WHERE `entry` IN (101858);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((202552,'spell_fallen_lion_listening'), (200891,'spell_fallen_lion_jace'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(202552,'spell_fallen_lion_listening'),
(200891,'spell_fallen_lion_jace');
DELETE FROM `creature` WHERE `guid` BETWEEN 461100 AND 461150 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461100,100449,0,1519,6292,'0',5513,-8426.71,217.116,155.347,1.32382,120,0,''),
(461101,100449,0,1519,6292,'0',5513,-8420.17,296.847,147.014,3.40097,120,0,''),
(461102,100449,0,1519,6292,'0',5513,-8419.6,202.859,155.347,0.07518,120,0,''),
(461103,100449,0,1519,6292,'0',5513,-8419.42,219.082,155.347,0.51795,120,0,''),
(461104,100449,0,1519,6292,'0',5513,-8419.41,294.252,147.014,2.44834,120,0,''),
(461105,100449,0,1519,6292,'0',5513,-8415.37,203.167,155.347,3.09366,120,0,''),
(461106,100449,0,1519,6292,'0',5513,-8415.02,304.597,147.014,6.12889,120,0,''),
(461107,100449,0,1519,6292,'0',5513,-8412.94,285.594,148.105,0.51795,120,0,''),
(461108,100449,0,1519,6292,'0',5513,-8410.17,283.995,148.849,3.92996,120,0,''),
(461109,100449,0,1519,6292,'0',5513,-8410.11,299.939,147.014,3.80869,120,0,''),
(461110,100449,0,1519,6292,'0',5513,-8409.2,282.708,149.251,0.64469,120,0,''),
(461111,100449,0,1519,6292,'0',5513,-8407.77,286.006,148.829,5.8153,120,0,''),
(461112,100449,0,1519,6292,'0',5513,-8404.01,224.37,155.347,6.21916,120,0,''),
(461113,100449,0,1519,6292,'0',5513,-8402.92,211.233,155.347,5.74044,120,0,''),
(461114,100449,0,1519,6292,'0',5513,-8402.01,322.76,147.014,2.78567,120,0,''),
(461115,100449,0,1519,6292,'0',5513,-8401.89,269.359,153.001,5.87349,120,0,''),
(461116,100449,0,1519,6292,'0',5513,-8400.06,283.108,150.596,4.7211,120,0,''),
(461117,100449,0,1519,6292,'0',5513,-8395.14,272.494,153.438,3.90845,120,0,''),
(461118,100449,0,1519,6292,'0',5513,-8391.99,275.74,153.293,5.7406,120,0,''),
(461119,100449,0,1519,6292,'0',5513,-8391.76,229.613,155.347,1.18152,120,0,''),
(461120,100449,0,1519,6292,'0',5513,-8386.28,321.884,147.014,5.26515,120,0,''),
(461121,100449,0,1519,6292,'0',5513,-8385.5,322.257,147.014,5.04833,120,0,''),
(461122,100449,0,1519,6292,'0',5513,-8384.37,315.955,147.014,1.49671,120,0,''),
(461123,100449,0,1519,6292,'0',5513,-8377.6,238.823,155.347,2.33428,120,0,''),
(461124,100449,0,1519,6292,'0',5513,-8375.19,266.031,155.347,0.61309,120,0,''),
(461125,100449,0,1519,6292,'0',5513,-8369.48,266.349,155.347,4.80393,120,0,''),
(461126,100449,0,1519,6292,'0',5513,-8366.64,250.792,155.347,6.26543,120,0,''),
(461127,100449,0,1519,6292,'0',5513,-8346.61,266.672,155.347,5.88722,120,0,''),
(461128,100449,0,1519,6292,'0',5513,-8342.91,274.193,155.347,3.91568,120,0,''),
(461129,100449,0,1519,6292,'0',5513,-8327.47,285.327,156.833,4.45676,120,0,''),
(461130,100449,0,1519,6292,'0',5513,-8327.31,285.29,156.833,4.43152,120,0,''),
(461131,100449,0,1519,6292,'0',5513,-8326.9,285.168,156.833,4.36311,120,0,''),
(461132,100449,0,1519,6292,'0',5513,-8325.33,244.014,155.347,5.03901,120,0,''),
(461133,100449,0,1519,6292,'0',5513,-8313.62,259.903,155.347,1.19727,120,0,''),
(461134,100449,0,1519,6292,'0',5513,-8307.52,293.097,156.833,0.46059,120,0,''),
(461135,100449,0,1519,6292,'0',5513,-8287.29,225.708,155.347,5.08852,120,0,''),
(461136,100449,0,1519,6292,'0',5513,-8282.91,224.596,155.347,3.93168,120,0,''),
(461137,100449,0,1519,6292,'0',5513,-8282.45,260.941,155.347,0.98017,120,0,''),
(461138,100754,0,1519,6292,'0',5513,-8393.57,245.253,155.347,3.04975,120,0,''),
(461139,100754,0,1519,6292,'0',5513,-8392.5,251.163,155.347,5.03743,120,0,''),
(461140,100428,0,1519,6292,'0',6481,-8367.55,230.07,156.774,0.11,120,0,''),
(461141,100429,0,1519,6292,'0',5513,-8362.45,231.27,156.99,2.25377,120,0,''),
(461142,100454,0,1519,6292,'0',5513,-8365.85,242.102,155.319,1.77846,120,0,''),
(461143,100456,0,1519,6292,'0',5513,-8359.48,238.394,156.157,1.80619,120,0,''),
(461144,100457,0,1519,6292,'0',5513,-8374.42,233.512,155.339,0.86925,120,0,''),
(461145,100458,0,1519,6292,'0',5513,-8369.16,233.302,156.157,0.92438,120,0,''),
(461146,100460,0,1519,6292,'0',5513,-8360.5,234.096,156.99,3.38531,120,0,''),
(461147,100675,0,1519,6292,'0',7510,-8369.7,240.366,155.308,5.39821,120,0,''),
(461148,100978,0,1519,6292,'0',5513,-8371.6,238.227,155.311,0.84101,120,0,''),
(461149,100979,0,1519,6292,'0',5513,-8364.74,237.819,156.157,3.50667,120,0,''),
(461150,111600,0,1519,6292,'0',5513,-8355.07,244.059,155.347,3.02122,120,0,'');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303320 AND 303320 AND `map`=0;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303320,245640,0,1519,6292,'0',5513,-8374.69,246.219,155.347,3.83248,0.94093,-0.33861,30,255,1);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (100428,100429,100454,100456,100457,100458,100460,100675);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(100428,100428,62748),
(100429,100429,65199),
(100454,100454,62751),
(100456,100456,32681),
(100457,100457,35095),
(100458,100458,62092),
(100460,100460,17822),
(100675,100675,60791);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (787,926,3053);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(926,100454,0),
(926,100456,1),
(926,100460,2),
(926,100428,3),
(926,100429,4),
(3053,100457,0),
(3053,100458,1),
(3053,100675,2),
(3053,100429,3),
(787,100429,0),
(787,100460,1),
(787,100458,2),
(787,100428,3);
DELETE FROM `conversation_line_template` WHERE `Id` IN (1876,1877,1878,1879,1880,1881,1883,1884,1885,1968,1969,2298,2299,2300,2301,5014,5015,6493,6494,6497,6555,8103);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(2301,9750,3),
(6555,12950,4),
(2300,5300,2),
(2298,0,0),
(2299,2350,1),
(6493,0,0),
(6494,6600,1),
(6497,13300,2),
(8103,17550,3),
(1876,0,0),
(1877,8350,1),
(1883,13150,2),
(1878,21800,3),
(1879,28650,1),
(1880,36000,0),
(1881,43200,3),
(1884,51350,1),
(1885,59250,0),
(1968,66600,3),
(1969,73900,0),
(5014,78750,3),
(5015,87550,0);
DELETE FROM `conversation_template` WHERE `Id` IN (787,926,3053);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(926,2301,15750,''),
(3053,6493,21350,''),
(787,1876,94750,'');

-- Associate the voices with the speakers in this room. Jace's entrance
-- is a personal summon and therefore uses the model actor in 3053.
UPDATE `conversation_actors` ca JOIN `creature` c ON ca.`ConversationActorId`=c.`id` AND c.`guid` BETWEEN 461100 AND 461150
SET ca.`ConversationActorGuid`=c.`guid`,ca.`ConversationActorId`=0
WHERE ca.`ConversationId` IN (787,926,3053) AND c.`id`<>100675;
