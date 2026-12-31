-- Jade Forest - Unleash Hell, Paint it Red! and Touching Ground
-- The cockpit carries a separate, aimable vehicle. Only the gunner has a vehicle action bar.
UPDATE `gameobject_template` SET `ScriptName`='go_jade_disembark' WHERE `Entry` IN (215682,215689);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((130396,'spell_jade_bombardment'),(130973,'spell_jade_bombardment'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(130396,'spell_jade_bombardment'),
(130973,'spell_jade_bombardment');

-- Visibility and terrain
DELETE FROM `terrain_swap_defaults` WHERE (`MapId`,`TerrainSwapMap`) IN ((870,972));
INSERT INTO `terrain_swap_defaults` (`MapId`,`TerrainSwapMap`,`Comment`) VALUES
(870,972,'Jade Forest - Thunder Hold battlefield');
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,816),(5785,817),(5785,818),(5785,819),(5785,820),(5785,821));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,816,'Garrosh''ar Point - attack run'),
(5785,817,'Thunder Hold - man the guns'),
(5785,818,'The Skyfire - parachutes'),
(5785,819,'Hellscream''s Fist - rappelling ropes'),
(5785,820,'Garrosh''ar Point - Sully at the landing'),
(5785,821,'Honeydew Glade - Nazgrim at the landing');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=816 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=817 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=818 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=819 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=25 AND `SourceGroup`=0 AND `SourceEntry` IN (972);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=820 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=821 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,816,5785,0,6,469,0,0,'Garrosh''ar Point - attack run'),
(26,816,5785,0,47,31732,10,0,'Garrosh''ar Point - attack run'),
(26,817,5785,0,6,67,0,0,'Thunder Hold - man the guns'),
(26,817,5785,0,47,31765,10,0,'Thunder Hold - man the guns'),
(26,818,5785,0,6,469,0,0,'The Skyfire - parachutes'),
(26,818,5785,0,47,31733,10,0,'The Skyfire - parachutes'),
(26,819,5785,0,6,67,0,0,'Hellscream''s Fist - rappelling ropes'),
(26,819,5785,0,47,31766,10,0,'Hellscream''s Fist - rappelling ropes'),
(25,0,972,0,6,67,0,0,'Jade Forest - Thunder Hold battlefield'),
(25,0,972,0,47,31765,74,0,'Jade Forest - Thunder Hold battlefield'),
(25,0,972,0,8,29694,0,1,'Jade Forest - Thunder Hold battlefield'),
(26,820,5785,0,6,469,0,0,'Garrosh''ar Point - Sully at the landing'),
(26,820,5785,0,47,31733,74,0,'Garrosh''ar Point - Sully at the landing'),
(26,820,5785,0,8,31735,0,1,'Garrosh''ar Point - Sully at the landing'),
(26,821,5785,0,6,67,0,0,'Honeydew Glade - Nazgrim at the landing'),
(26,821,5785,0,47,31766,74,0,'Honeydew Glade - Nazgrim at the landing'),
(26,821,5785,0,8,31769,0,1,'Honeydew Glade - Nazgrim at the landing');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_board_gun',`faction`=35,`unit_flags`=0 WHERE `Entry` IN (66297,66674,66676,66677);
UPDATE `creature_template` SET `VehicleId`=2458,`InhabitType`=4,`unit_flags`=768 WHERE `Entry` IN (66295);
UPDATE `creature_template` SET `VehicleId`=2459,`InhabitType`=4,`spell1`=130396,`unit_flags`=768,`ScriptName`='npc_jade_gunner' WHERE `Entry` IN (66299);
UPDATE `creature_template` SET `spell1`=130973,`unit_flags`=768,`ScriptName`='npc_jade_gunner' WHERE `Entry` IN (66183);
UPDATE `creature_template` SET `ScriptName`='npc_jade_descent',`InhabitType`=4,`unit_flags`=768 WHERE `Entry` IN (66578,66640);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 465250 AND 465255;
DELETE FROM `creature` WHERE `guid` BETWEEN 465250 AND 465255;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(465250,66297,870,816,971,0,0,-653.568,-1482.47,130.202,5.09636,60,0,0,0,0,''),
(465251,66674,870,817,1076,0,0,3164.6,-740.267,301.586,4.9559,60,0,0,0,0,''),
(465252,66677,870,817,1076,0,0,3139.81,-749.767,301.576,5.19867,60,0,0,0,0,''),
(465253,66676,870,817,1076,0,0,3152.18,-745.01,301,5.03464,60,0,0,0,0,''),
(465254,54616,870,820,-1,0,0,-564.589,-1595.41,14.1616,0,60,0,0,0,0,''),
(465255,66190,870,821,-1,0,0,3123.55,-756.69,227.977,0,60,0,0,0,0,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304050 AND 304069;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304050,215682,870,818,971,-667.99,-1501.56,131.384,5.27838,0.33234,0.606198,-0.3474,0.633551,30,255,1,''),
(304051,215682,870,818,971,-668.684,-1501.77,131.554,4.62663,0.338554,0.322528,-0.648136,0.601063,30,255,1,''),
(304052,215682,870,818,971,-668.439,-1501.95,131.494,1.92848,-0.389085,0.259337,0.728882,0.500088,30,255,1,''),
(304053,215682,870,818,971,-668.391,-1501.98,131.387,4.80347,0.4656,0.511023,-0.48667,0.534064,30,255,1,''),
(304054,215682,870,818,971,-668.903,-1501.86,131.629,5.96362,0.111243,0.347199,-0.168982,0.915709,30,255,1,''),
(304055,215682,870,818,971,-668.7,-1502,131.41,5.67608,0.206033,0.659906,-0.215393,0.689695,30,255,1,''),
(304056,215682,870,818,971,-668.778,-1502.05,131.543,1.08396,-0.248627,0.396015,0.459912,0.754876,30,255,1,''),
(304057,215682,870,818,971,-666.273,-1502.51,131.387,6.04719,0.080747,0.68659,-0.084451,0.717595,30,255,1,''),
(304058,215682,870,818,971,-666.309,-1502.55,131.494,3.17223,0.467324,0.015868,-0.883758,0.018144,30,255,1,''),
(304059,215682,870,818,971,-666.562,-1502.72,131.554,5.87033,0.08729,0.459374,-0.17666,0.866111,30,255,1,''),
(304060,215682,870,818,971,-666.349,-1502.81,131.41,0.636565,-0.21696,0.656396,0.226704,0.68606,30,255,1,''),
(304061,215682,870,818,971,-666.325,-1502.9,131.543,2.32767,-0.43278,0.177045,0.813564,0.345644,30,255,1,''),
(304062,215682,870,818,971,-666.549,-1502.96,131.629,0.924137,-0.11184,0.347008,0.39609,0.842728,30,255,1,''),
(304063,215682,870,818,971,-668.17,-1502.97,131.4,0.580255,-0.198396,0.662243,0.207301,0.69217,30,255,1,''),
(304064,215682,870,818,971,-667.675,-1503.06,131.403,1.51078,-0.474431,0.502833,0.495817,0.525585,30,255,1,''),
(304065,215682,870,818,971,-666.399,-1503.26,131.513,1.57044,-0.395935,0.442892,0.551175,0.585908,30,255,1,''),
(304066,215689,870,819,1076,3135.22,-748.389,301.812,2.11314,0,0,0,1,30,255,1,''),
(304067,215689,870,819,1076,3154.56,-742.438,300.904,2.4274,0,0,0,1,30,255,1,''),
(304068,215689,870,819,1076,3166.86,-737.24,301.774,2.5122,0,0,0,1,30,255,1,''),
(304069,215562,870,816,-1,-979,-1471,-3.05,1.5708,0,0,0.707108,0.707105,30,255,1,'');
