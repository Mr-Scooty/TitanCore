-- Raze the Black City. The three dreadlords share a rise above the imp
-- camp. Baelinar and Varudis use reconstructed positions on the plateau.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2780,`DamageModifier`=0.14 WHERE `entry` IN (102697,102699);
DELETE FROM `creature` WHERE `guid` BETWEEN 461651 AND 461652 AND `map`=1460;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461651,102697,1460,7534,7547,'12',0,1365.98,2285.42,32.421,2.364,7200,0,'npc_broken_shore_demon'),
(461652,102699,1460,7534,7547,'12',0,1367.88,2306.06,32.522,3.593,7200,0,'npc_broken_shore_demon');

-- Keep a supply of Legion troops for parties that already cleared a pack
-- before reaching this stage. Named enemies and objectives stay down.
UPDATE `creature` SET `spawntimesecs`=45
WHERE `map`=1460 AND `guid` BETWEEN 460650 AND 460850 AND `ScriptName`='npc_broken_shore_demon'
  AND `id` IN (90506,91967,91970,94189,94190,94191,97510,102696,102701,102702,102706,110616,110617);

-- Buff plants on the approach to the Legion Gateway.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303763 AND 303766 AND `map`=1460;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303763,241523,1460,7534,8290,'12',0,1188.24,2430.2,36.8834,1.00209,0.48034,0.87708,86400,255,1),
(303764,241535,1460,7534,8290,'12',0,1161.79,2491.54,33.754,1.00209,0.48034,0.87708,86400,255,1),
(303765,241538,1460,7534,8290,'12',0,1169.39,2411.01,32.9258,1.00209,0.48034,0.87708,86400,255,1),
(303766,241538,1460,7534,8290,'12',0,1192.87,2484.3,37.8795,1.00209,0.48034,0.87708,86400,255,1);
