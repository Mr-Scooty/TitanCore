-- The Battle for Broken Shore. The Highlord and Krosus.
-- These faction leaders fight on opposite sides of the same lava pool.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2879,`DamageModifier`=0.14 WHERE `entry` IN (90708,90709,90710,90711,90712,93704,97525,112920,112921);
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2780,`DamageModifier`=0.14 WHERE `entry` IN (113130,113131);
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2780,`DamageModifier`=0.24,`InhabitType`=7 WHERE `entry`=90544;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`InhabitType`=4,`unit_flags`=770 WHERE `entry` IN (91951,94276);
UPDATE `creature_template` SET `unit_flags`=33555200,`InhabitType`=4 WHERE `entry`=113129;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=186589;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,186589,31,3,91951,'Fel Chains targets Tirion Fordring');
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (113130,113131,112920);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(113130,98,110),
(113131,98,110),
(112920,98,110);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_broken_shore_krosus' WHERE `entry` IN (90544);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_broken_shore_demon' WHERE `entry` IN (113130,113131);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((221079,'spell_broken_shore_fel_missile'), (221081,'spell_broken_shore_fel_missile'), (225170,'spell_broken_shore_fel_missile'), (225172,'spell_broken_shore_fel_missile'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(221079,'spell_broken_shore_fel_missile'),
(221081,'spell_broken_shore_fel_missile'),
(225170,'spell_broken_shore_fel_missile'),
(225172,'spell_broken_shore_fel_missile');

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (90709,90711,90713,90714,91951,94276);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(90709,90709,73184),
(90711,90711,73183),
(90713,90713,70626),
(90714,90714,73181),
(91951,91951,63921),
(94276,94276,63920);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (1788,1794,3581,3582,3583,3584);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(1788,90713,0),
(1788,90709,1),
(1788,91951,2),
(1788,94276,3),
(3581,90713,0),
(3581,90709,1),
(3581,90714,2),
(3582,90709,0),
(3582,90713,1),
(3583,90713,0),
(3583,90709,1),
(3584,90713,0),
(3584,90709,1),
(1794,90711,0),
(1794,90714,1),
(1794,94276,2);
DELETE FROM `conversation_line_template` WHERE `Id` IN (3804,3805,3813,3826,3828,7966,7967,8001,8002,8003,8004,8005,8006,8008,8009,8010,8011);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(3805,0,0),
(7966,3401,1),
(3813,7503,2),
(3804,12586,3),
(8001,0,0),
(8002,3117,1),
(8008,8530,2),
(8003,0,0),
(8004,3271,1),
(8005,0,0),
(8006,3503,1),
(8009,0,0),
(8010,5234,1),
(8011,11687,0),
(7967,0,0),
(3828,1850,1),
(3826,4048,2);
DELETE FROM `conversation_template` WHERE `Id` IN (1788,1794,3581,3582,3583,3584);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(1788,3805,28036,''),
(3581,8001,13944,''),
(3582,8003,11399,''),
(3583,8005,7607,''),
(3584,8009,16980,''),
(1794,7967,13048,'');

-- The trail of fallen crusaders and the two armies at the Tomb Approach.
DELETE FROM `creature` WHERE `guid` BETWEEN 460850 AND 460898 AND `map`=1460;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(460850,90544,1460,7534,8120,'12',0,1481.25,1715.59,35.159,1.2195,7200,0,''),
(460851,91951,1460,7534,8120,'12',0,1494.65,1750.54,40.326,5.37255,7200,0,''),
(460852,92074,1460,7534,8120,'12',0,1497.5,1887.75,38.8395,5.97873,7200,0,''),
(460853,94276,1460,7534,8120,'12',0,1529.55,1742.17,53.3137,2.72479,7200,0,''),
(460854,105217,1460,7534,8120,'12',0,1474.56,1850.67,37.4746,4.60784,7200,0,'npc_broken_shore_casualty'),
(460855,105217,1460,7534,8120,'12',0,1483.23,1871.73,37.6634,3.43417,7200,0,'npc_broken_shore_casualty'),
(460856,105217,1460,7534,8120,'12',0,1489.88,1804.75,37.3311,4.87403,7200,0,'npc_broken_shore_casualty'),
(460857,105217,1460,7534,8120,'12',0,1510.8,1802.07,37.3977,5.40341,7200,0,'npc_broken_shore_casualty'),
(460858,105217,1460,7534,8120,'12',0,1513.47,1849.16,37.5108,4.67346,7200,0,'npc_broken_shore_casualty'),
(460859,105217,1460,7534,8120,'12',0,1519.05,1824.89,37.4748,4.56434,7200,0,'npc_broken_shore_casualty'),
(460860,105217,1460,7534,8120,'12',0,1539.57,1817.75,37.5108,4.34605,7200,0,'npc_broken_shore_casualty'),
(460861,110941,1460,7534,8120,'12',0,1408.68,2045.83,29.0951,5.88374,7200,0,'npc_broken_shore_casualty'),
(460862,110941,1460,7534,8120,'12',0,1415.42,2010.33,26.0756,3.99217,7200,0,'npc_broken_shore_casualty'),
(460863,110941,1460,7534,8120,'12',0,1423.69,2063.93,35.0531,4.40447,7200,0,'npc_broken_shore_casualty'),
(460864,110941,1460,7534,8120,'12',0,1429.34,2001.32,26.0756,0.64504,7200,0,'npc_broken_shore_casualty'),
(460865,110941,1460,7534,8120,'12',0,1438.25,1952.14,29.002,2.38397,7200,0,'npc_broken_shore_casualty'),
(460866,110941,1460,7534,8120,'12',0,1439.18,1964.53,27.4928,1.48366,7200,0,'npc_broken_shore_casualty'),
(460867,110941,1460,7534,8120,'12',0,1442.87,2073.1,42.0898,2.52805,7200,0,'npc_broken_shore_casualty'),
(460868,110941,1460,7534,8120,'12',0,1442.9,2079.99,41.2063,5.67469,7200,0,'npc_broken_shore_casualty'),
(460869,110941,1460,7534,8120,'12',0,1442.93,2076.83,41.761,0.10852,7200,0,'npc_broken_shore_casualty'),
(460870,110941,1460,7534,8120,'12',0,1445.82,2076.23,41.9362,2.31847,7200,0,'npc_broken_shore_casualty'),
(460871,110941,1460,7534,8120,'12',0,1446.77,2081.1,41.4759,4.28777,7200,0,'npc_broken_shore_casualty'),
(460872,110941,1460,7534,8120,'12',0,1464.27,1944.07,31.1561,1.66009,7200,0,'npc_broken_shore_casualty'),
(460873,112977,1460,7534,8453,'12',0,1372.05,1749.41,34.2243,3.6606,7200,0,'npc_broken_shore_casualty'),
(460874,112977,1460,7534,8453,'12',0,1376.85,1728.87,34.2243,4.18998,7200,0,'npc_broken_shore_casualty'),
(460875,112977,1460,7534,8453,'12',0,1401.12,1729.13,34.2243,3.35091,7200,0,'npc_broken_shore_casualty'),
(460876,112977,1460,7534,8453,'12',0,1401.6,1707.4,34.2243,3.13263,7200,0,'npc_broken_shore_casualty'),
(460877,112977,1460,7534,8453,'12',0,1409.7,1779.83,34.2243,3.39442,7200,0,'npc_broken_shore_casualty'),
(460878,112977,1460,7534,8453,'12',0,1421.91,1742.84,34.2243,3.46004,7200,0,'npc_broken_shore_casualty'),
(460879,112977,1460,7534,8453,'12',0,1432.47,1779.06,34.2617,2.22074,7200,0,'npc_broken_shore_casualty'),
(460880,113129,1460,7534,8453,'12',0,1455.33,1793.2,2.55081,2.34381,7200,0,''),
(460881,113129,1460,7534,8453,'12',0,1459.23,1795.7,2.55109,2.51102,7200,0,''),
(460882,90709,1460,7534,8453,'12',0,1427.27,1776.18,34.2243,0.05,7200,0,'npc_broken_shore_horde'),
(460883,90711,1460,7534,8453,'12',0,1428,1773,34.2243,0.11,7200,0,'npc_broken_shore_horde'),
(460884,90708,1460,7534,8453,'12',0,1423,1777,34.2243,0.22,7200,0,'npc_broken_shore_horde'),
(460885,90710,1460,7534,8453,'12',0,1429,1770,34.2243,0.01,7200,0,'npc_broken_shore_horde'),
(460886,97525,1460,7534,8453,'12',0,1427.73,1767,34.2243,0.1,7200,0,'npc_broken_shore_horde'),
(460887,112920,1460,7534,8453,'12',0,1420.1,1767,34.2243,0.015,7200,0,'npc_broken_shore_horde'),
(460888,97525,1460,7534,8453,'12',0,1428.83,1764,34.2243,0.1,7200,0,'npc_broken_shore_horde'),
(460889,112920,1460,7534,8453,'12',0,1421.4,1764,34.2243,0.015,7200,0,'npc_broken_shore_horde'),
(460890,97525,1460,7534,8453,'12',0,1429.93,1761,34.2243,0.1,7200,0,'npc_broken_shore_horde'),
(460891,112920,1460,7534,8453,'12',0,1422.7,1761,34.2243,0.015,7200,0,'npc_broken_shore_horde'),
(460892,97525,1460,7534,8453,'12',0,1431.03,1758,34.2243,0.1,7200,0,'npc_broken_shore_horde'),
(460893,112920,1460,7534,8453,'12',0,1424,1758,34.2243,0.015,7200,0,'npc_broken_shore_horde'),
(460894,97525,1460,7534,8453,'12',0,1432.13,1755,34.2243,0.1,7200,0,'npc_broken_shore_horde'),
(460895,112920,1460,7534,8453,'12',0,1425.3,1755,34.2243,0.015,7200,0,'npc_broken_shore_horde'),
(460896,93704,1460,7534,8453,'12',0,1427.3,1782.3,34.2249,6.22,7200,0,'npc_broken_shore_horde'),
(460897,93704,1460,7534,8453,'12',0,1424,1786,34.2243,6.05,7200,0,'npc_broken_shore_horde'),
(460898,90712,1460,7534,8453,'12',0,1419.2,1761.1,34.2243,6.18,7200,0,'npc_broken_shore_horde');
