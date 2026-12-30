-- The Battle for Broken Shore. Find Varian, then push through to the portal.
-- Spell 218636 gives the scene its distant view. 227791 moves the group
-- back to the cliff. Both destinations are already supplied by TDB.
UPDATE `scene_template` SET `ScriptName`='scene_broken_shore_cliff' WHERE `SceneId`=1356 AND `ScriptPackageID`=1678;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2879,`DamageModifier`=0.14 WHERE `entry` IN (90713,90716,91949,92122,94209,97503);
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2780,`DamageModifier`=0.18 WHERE `entry` IN (90525,92564,101667);
UPDATE `creature_template` SET `unit_flags`=262144 WHERE `entry`=101667;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100 WHERE `entry`=101632;
UPDATE `creature_template` SET `unit_flags`=33555200,`InhabitType`=4 WHERE `entry`=101103;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_broken_shore_demon' WHERE `entry` IN (92564);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_broken_shore_shielded_anchor' WHERE `entry` IN (101667);
DELETE FROM `creature` WHERE `guid` BETWEEN 460600 AND 460633 AND `map`=1460;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(460600,90525,1460,7534,8290,'12',0,1208.73,2424.49,41.662,3.89131,7200,0,'npc_broken_shore_demon'),
(460601,90525,1460,7534,8290,'12',0,1215.46,2464.72,42.004,1.77422,7200,0,'npc_broken_shore_demon'),
(460602,90525,1460,7534,8290,'12',0,1228.48,2427.21,44,4.56045,7200,0,'npc_broken_shore_demon'),
(460603,90525,1460,7534,8290,'12',0,1235.89,2456.35,43.986,1.52636,7200,0,'npc_broken_shore_demon'),
(460604,90713,1460,7534,8290,'12',0,1120.41,2484.16,38.641,5.73741,7200,0,'npc_broken_shore_alliance'),
(460605,90716,1460,7534,8290,'12',0,1117.47,2471.08,36.943,5.89166,7200,0,'npc_broken_shore_alliance'),
(460606,91949,1460,7534,8290,'12',0,1118.57,2476.24,37.504,5.57694,7200,0,'npc_broken_shore_alliance'),
(460607,91949,1460,7534,8290,'12',0,1131.26,2467.48,35.721,0.82084,7200,0,'npc_broken_shore_alliance'),
(460608,91949,1460,7534,8290,'12',0,1137.03,2472.63,35.507,6.00719,7200,0,'npc_broken_shore_alliance'),
(460609,91949,1460,7534,8290,'12',0,1149.9,2478.77,34.047,2.93907,7200,0,'npc_broken_shore_alliance'),
(460610,91949,1460,7534,8290,'12',0,1151.56,2482.03,33.838,0.70545,7200,0,'npc_broken_shore_alliance'),
(460611,92074,1460,7534,8290,'12',0,1117.4,2504.59,42.039,0.29616,7200,0,''),
(460612,92074,1460,7534,8290,'12',0,1128.71,2508.51,41.813,3.55668,7200,0,''),
(460613,92122,1460,7534,8290,'12',0,1115.24,2467.02,36.622,0.02551,7200,0,'npc_broken_shore_alliance'),
(460614,92122,1460,7534,8290,'12',0,1117.48,2465.84,36.552,0.02551,7200,0,'npc_broken_shore_alliance'),
(460615,92122,1460,7534,8290,'12',0,1153.31,2474.38,33.735,0.40687,7200,0,'npc_broken_shore_alliance'),
(460616,92564,1460,7534,8290,'12',0,1123.95,2471.09,36.65,2.88382,7200,0,''),
(460617,94209,1460,7534,8290,'12',0,1128.1,2455.79,35.919,5.71713,7200,0,'npc_broken_shore_alliance'),
(460618,94209,1460,7534,8290,'12',0,1132.22,2466.17,35.534,3.81015,7200,0,'npc_broken_shore_alliance'),
(460619,94209,1460,7534,8290,'12',0,1132.78,2466.66,35.505,3.68913,7200,0,'npc_broken_shore_alliance'),
(460620,94209,1460,7534,8290,'12',0,1142.46,2464.13,34.345,4.62297,7200,0,'npc_broken_shore_alliance'),
(460621,97503,1460,7534,8290,'12',0,1134.54,2463.28,35.117,5.05966,7200,0,'npc_broken_shore_alliance'),
(460622,97503,1460,7534,8290,'12',0,1134.65,2467.68,35.382,5.12843,7200,0,'npc_broken_shore_alliance'),
(460623,97503,1460,7534,8290,'12',0,1137.45,2468.03,35.109,4.92703,7200,0,'npc_broken_shore_alliance'),
(460624,101632,1460,7534,8290,'12',0,1151.14,2441.91,33.118,2.52622,7200,0,'npc_broken_shore_casualty'),
(460625,101632,1460,7534,8290,'12',0,1175.37,2480.03,34.147,4.68219,7200,0,'npc_broken_shore_casualty'),
(460626,101667,1460,7534,8290,'12',0,1202.01,2421.13,40.34,0,7200,0,''),
(460627,101667,1460,7534,8290,'12',0,1213.72,2471.76,42.34,0.18986,7200,0,''),
(460628,101667,1460,7534,8290,'12',0,1225.77,2421.23,44.595,0,7200,0,''),
(460629,101667,1460,7534,8290,'12',0,1234.63,2463.93,44.407,0,7200,0,''),
(460630,55091,1460,7534,8290,'12',0,1241.09,2442.19,56.2819,3.00197,7200,0,''),
(460631,101103,1460,7534,8290,'12',0,1075.81,2091.1,201.454,3.7884,7200,0,''),
(460632,101103,1460,7534,8290,'12',0,1075.81,2291.56,150.083,2.3302,7200,0,''),
(460633,108990,1460,7534,8290,'12',0,762.582,2055.25,60.439,0.78535,7200,0,'npc_broken_shore_casualty');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303220 AND 303220 AND `map`=1460;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303220,240211,1460,7534,8290,'12',0,1241.09,2442.19,56.1985,3.00195,0.99756,0.06976,86400,255,1);
