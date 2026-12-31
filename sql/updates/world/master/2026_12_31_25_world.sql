-- Jade Forest - Serenity Falls - Forensic Science and the missing supplies
DELETE FROM `quest_template_addon` WHERE `ID` IN (29822,29827,31112);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29827,29815,0,-29827,0),
(31112,29821,0,-29827,1),
(29822,29827,0,0,0);

-- Rivett's Rocket Jumpers require spell focus 1773 at each end of the crossing.
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((122836,0),(122846,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(122846,0,870,2228.13,-157.37,303.52),
(122836,0,870,2394.81,-222.4,304.05);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (122816);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,122816,0,31,3,62870,'Jade Forest - Ping Bunny'),
(13,1,122816,1,31,3,62891,'Jade Forest - Ping Bunny');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((122816,'spell_jade_rocket_jumpers'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(122816,'spell_jade_rocket_jumpers');

-- The flowering shore
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55610,62923);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55610,80,90),
(62923,80,90);
DELETE FROM `creature_loot_template` WHERE (`Entry`,`Item`) IN ((55610,74621),(62930,74623));
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`MinCount`,`MaxCount`,`Comment`) VALUES
(55610,74621,99,1,1,1,'Jade Forest - Viscous Chlorophyll'),
(62930,74623,53,1,1,1,'Jade Forest - Emergency Supplies');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (62930);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(62930,0,0,0,100,5000,7000,9000,13000,11,122301,0,2,'Water Sprite - In combat - Cast Water Bolt');

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,933));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,933,'Serenity Falls - Rivett''s supply crate');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=933 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,933,5785,0,6,67,0,0,'Serenity Falls - Rivett''s supply crate'),
(26,933,5785,0,8,31999,0,0,'Serenity Falls - Rivett''s supply crate'),
(26,933,5785,0,8,31112,0,1,'Serenity Falls - Rivett''s supply crate');

-- Creature interactions
UPDATE `creature_template` SET `unit_flags`=0,`lootid`=55610 WHERE `Entry` IN (55610);
UPDATE `creature_template` SET `lootid`=62930,`AIName`='SmartAI' WHERE `Entry` IN (62930);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467350 AND 467386;
DELETE FROM `creature` WHERE `guid` BETWEEN 467350 AND 467386;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467350,62923,870,933,-1,0,0,2228.03,-145.125,304.33,4.08636,60,0,0,0,0,''),
(467351,62891,870,933,-1,0,0,2228.13,-157.372,303.525,0,60,0,0,0,0,''),
(467352,62870,870,933,-1,0,0,2394.81,-222.401,304.047,0,60,0,0,0,0,''),
(467353,55610,870,0,-1,0,0,2464.98,-439.071,324.515,5.20108,35,0,0,0,0,''),
(467354,55610,870,0,-1,0,0,2304.66,-342.562,316.942,1.74533,35,0,0,0,0,''),
(467355,55610,870,0,-1,0,0,2388.41,-348.536,317.811,0.628318,35,0,0,0,0,''),
(467356,55610,870,0,-1,0,0,2289.28,-367.307,317.759,4.18879,35,0,0,0,0,''),
(467357,55610,870,0,-1,0,0,2249.16,-381.285,317.742,1.58825,35,0,0,0,0,''),
(467358,55610,870,0,-1,0,0,2495.94,-316.958,303.184,4.85202,35,0,0,0,0,''),
(467359,55610,870,0,-1,0,0,2433.12,-394.786,322.103,3.21141,35,0,0,0,0,''),
(467360,55610,870,0,-1,0,0,2433.09,-311.865,319.651,5.32325,35,0,0,0,0,''),
(467361,55610,870,0,-1,0,0,2420.89,-342.182,315.329,5.2207,35,0,0,0,0,''),
(467362,55610,870,0,-1,0,0,2413.93,-223.592,309.993,-2.09439,35,0,0,0,0,''),
(467363,55610,870,0,-1,0,0,2373.34,-292.264,320.339,1.65806,35,0,0,0,0,''),
(467364,62930,870,0,-1,0,0,2487.5,-347.916,340.222,3.72931,45,0,0,0,0,''),
(467365,62930,870,0,-1,0,0,2495.38,-388.884,341.445,3.28898,45,0,0,0,0,''),
(467366,62930,870,0,-1,0,0,2474.47,-418.586,319.948,5.57051,45,0,0,0,0,''),
(467367,62930,870,0,-1,0,0,2476.87,-417.264,319.426,0.523206,45,0,0,0,0,''),
(467368,62930,870,0,-1,0,0,2320.75,-327.58,313.227,3.55581,45,0,0,0,0,''),
(467369,62930,870,0,-1,0,0,2355.39,-309.052,317.86,0.502958,45,0,0,0,0,''),
(467370,62930,870,0,-1,0,0,2366.56,-341.828,317.746,3.96325,45,0,0,0,0,''),
(467371,62930,870,0,-1,0,0,2387.41,-348.477,317.959,0.780853,45,0,0,0,0,''),
(467372,62930,870,0,-1,0,0,2368.71,-314.887,315.586,1.11075,45,0,0,0,0,''),
(467373,62930,870,0,-1,0,0,2366.98,-267.767,321.904,2.71649,45,0,0,0,0,''),
(467374,62930,870,0,-1,0,0,2266.59,-361.311,317.503,2.28837,45,0,0,0,0,''),
(467375,62930,870,0,-1,0,0,2326.1,-294.174,304.762,2.28837,45,0,0,0,0,''),
(467376,62930,870,0,-1,0,0,2439.54,-273.21,323.502,1.14879,45,0,0,0,0,''),
(467377,62930,870,0,-1,0,0,2436.39,-268.642,323.236,0.096109,45,0,0,0,0,''),
(467378,62930,870,0,-1,0,0,2407.78,-259.746,320.066,4.51828,45,0,0,0,0,''),
(467379,62930,870,0,-1,0,0,2397.91,-222.776,304.089,2.28837,45,0,0,0,0,''),
(467380,62930,870,0,-1,0,0,2432.68,-349.33,314.785,0.012033,45,0,0,0,0,''),
(467381,62930,870,0,-1,0,0,2441.08,-323.898,316.066,5.42889,45,0,0,0,0,''),
(467382,62930,870,0,-1,0,0,2435.65,-379.866,319.508,6.07712,45,0,0,0,0,''),
(467383,62930,870,0,-1,0,0,2443.82,-381.068,320.031,3.32376,45,0,0,0,0,''),
(467384,62930,870,0,-1,0,0,2449.4,-350.795,314.931,3.18189,45,0,0,0,0,''),
(467385,62930,870,0,-1,0,0,2474.67,-327.648,315.306,5.70083,45,0,0,0,0,''),
(467386,62930,870,0,-1,0,0,2429.68,-286.097,323.047,2.15167,45,0,0,0,0,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304950 AND 304952;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304950,212736,870,933,-1,2227.48,-145.566,304.254,0,0,0,0,1,30,255,1,''),
(304951,212654,870,933,-1,2228.13,-157.372,303.525,0,0,0,0.0,1.0,30,255,1,''),
(304952,212654,870,933,-1,2394.81,-222.401,304.047,0,0,0,0.0,1.0,30,255,1,'');
