-- Jade Forest - The White Pawn and the wreck of the Vanguard
DELETE FROM `quest_template_addon` WHERE `ID` IN (29553,29555,29556,29558,29559,29560,29562,29759);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29555,31745,0,-29555,0),
(29556,31745,0,-29555,0),
(29553,29555,0,0,0),
(29558,29553,0,-29558,0),
(29559,29553,0,-29558,0),
(29560,29553,0,-29558,0),
(29759,29558,0,0,0),
(29562,29759,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_vanguard' WHERE `ID` IN (29555,29556,29553);

-- Three separate finds feed the one visible Clues found counter. Hidden, optional objectives keep track across logouts.
DELETE FROM `quest_objectives` WHERE `ID` IN (870001,870002,870003);
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Description`) VALUES
(870001,29555,0,2,1,55168,1,12,''),
(870002,29555,0,3,2,55155,1,12,''),
(870003,29555,0,4,4,55167,1,12,'');
DELETE FROM `npc_text` WHERE `ID` IN (870010,870011,870012,870013,870014,870015,870016);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870010,1,53490),
(870011,1,53491),
(870012,1,53489),
(870013,1,53510),
(870014,1,53506),
(870015,1,53507),
(870016,1,53508);
DELETE FROM `creature_loot_template` WHERE (`Entry`,`Item`) IN ((66148,89603));
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`MinCount`,`MaxCount`,`Comment`) VALUES
(66148,89603,100,1,1,1,'Jade Forest - Encoded Captain''s Log');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (66148,57119,66153,66106);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(66148,0,0,0,100,2000,4000,10000,14000,11,131733,0,1,'Hozen Diver - In combat - Cast Flail Blindly'),
(57119,0,0,0,100,2000,4000,10000,14000,11,130803,0,2,'Hozen Ravager - In combat - Cast Banana Toss'),
(57119,0,1,0,100,5000,7000,13000,17000,11,114974,0,2,'Hozen Ravager - In combat - Cast Impale'),
(57119,0,2,0,100,8000,10000,16000,20000,11,115062,0,2,'Hozen Ravager - In combat - Cast Throw Spear'),
(66153,0,0,0,100,2000,4000,10000,14000,11,130803,0,2,'Hozen Scavenger - In combat - Cast Banana Toss'),
(66153,0,1,0,100,5000,7000,13000,17000,11,114974,0,2,'Hozen Scavenger - In combat - Cast Impale'),
(66106,0,0,0,100,2000,4000,10000,14000,11,130803,0,2,'Hozen Scavenger - In combat - Cast Banana Toss'),
(66106,0,1,0,100,5000,7000,13000,17000,11,114974,0,2,'Hozen Scavenger - In combat - Cast Impale');

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,889),(5785,890),(5785,891),(5785,892));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,889,'Wreck of the Vanguard - Nodd Codejack'),
(5785,890,'The White Pawn - the guard, banner and journal'),
(5785,891,'Slingtail Pits - imprisoned leaders'),
(5785,892,'Wreck of the Vanguard - scavengers');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=889 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=890 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=891 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=892 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,889,5785,0,6,469,0,0,'Wreck of the Vanguard - Nodd Codejack'),
(26,889,5785,0,8,31745,0,0,'Wreck of the Vanguard - Nodd Codejack'),
(26,889,5785,0,8,29553,0,1,'Wreck of the Vanguard - Nodd Codejack'),
(26,890,5785,0,6,469,0,0,'The White Pawn - the guard, banner and journal'),
(26,890,5785,0,47,29555,10,0,'The White Pawn - the guard, banner and journal'),
(26,891,5785,0,6,469,0,0,'Slingtail Pits - imprisoned leaders'),
(26,891,5785,0,47,29553,74,0,'Slingtail Pits - imprisoned leaders'),
(26,891,5785,0,8,29562,0,1,'Slingtail Pits - imprisoned leaders'),
(26,892,5785,0,6,469,0,0,'Wreck of the Vanguard - scavengers'),
(26,892,5785,0,8,31745,0,0,'Wreck of the Vanguard - scavengers');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_vanguard_clue',`npcflag`=1,`unit_flags`=768,`unit_flags2`=2048 WHERE `Entry` IN (55168,55155,55167,55173,55174,55175,55176);
UPDATE `creature_template` SET `lootid`=66148,`AIName`='SmartAI' WHERE `Entry` IN (66148);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `Entry` IN (57119,66153,66106);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 466400 AND 466434;
DELETE FROM `creature` WHERE `guid` BETWEEN 466400 AND 466434;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(466400,55168,870,890,-1,0,0,-545.215,-2025.24,6.66184,0.692201,60,0,0,0,0,''),
(466401,55155,870,890,-1,0,0,-549.076,-2038.77,-2.95543,0.692201,60,0,0,0,0,''),
(466402,55167,870,890,-1,0,0,-572.811,-2050.03,-7.12143,0.66553,60,0,0,0,0,''),
(466403,55173,870,890,-1,0,0,-569.847,-2049.05,1.71641,5.20108,60,0,0,0,0,''),
(466404,55176,870,890,-1,0,0,-559.429,-2045.17,3.8319,1.09956,60,0,0,0,0,''),
(466405,55175,870,890,-1,0,0,-579.715,-2067.36,-1.74182,6.16101,60,0,0,0,0,''),
(466406,55174,870,890,-1,0,0,-563.378,-2052.75,-12.8142,4.95674,60,0,0,0,0,''),
(466407,54615,870,889,-1,0,1,-455.594,-2068.4,28.8145,3.35211,60,0,0,0,33536,''),
(466408,66148,870,892,-1,0,0,-578.086,-2053.39,-5.95877,0.863635,25,0,0,0,0,''),
(466409,66148,870,892,-1,0,0,-578.965,-2073.13,-11.823,0.85751,35,0,0,0,0,''),
(466410,66148,870,892,-1,0,0,-597.779,-2064.32,-8.75003,6.0914,35,0,0,0,0,''),
(466411,66148,870,892,-1,0,0,-596.307,-2045.22,-3.72816,3.8436,35,0,0,0,0,''),
(466412,66148,870,892,-1,0,0,-555.061,-2040.22,-6.0296,0.739696,35,0,0,0,0,''),
(466413,66148,870,892,-1,0,0,-559.736,-2074.94,-12.3982,1.25728,35,0,0,0,0,''),
(466414,66153,870,892,-1,0,0,-514.904,-1987.17,4.5997,3.89723,40,0,0,0,0,''),
(466415,66153,870,892,-1,0,0,-482.432,-2014.74,4.57405,3.09203,40,0,0,0,0,''),
(466416,66153,870,892,-1,0,0,-568.15,-2002.43,2.67922,2.48559,40,0,0,0,0,''),
(466417,66153,870,892,-1,0,0,-557.438,-2043.39,1.03938,3.81883,40,0,0,0,0,''),
(466418,66153,870,892,-1,0,0,-582.748,-2067.25,-1.68039,0.063172,40,0,0,0,0,''),
(466419,66153,870,892,-1,0,0,-522.979,-2007.18,2.16833,-1.19067,40,0,0,0,0,''),
(466420,66153,870,892,-1,0,0,-498.674,-2055.61,2.32947,4.26901,40,0,0,0,0,''),
(466421,66153,870,892,-1,0,0,-494.658,-2079.53,4.13543,0.683922,40,0,0,0,0,''),
(466422,66153,870,892,-1,0,0,-550.247,-2102.4,1.3919,3.93634,40,0,0,0,0,''),
(466423,66106,870,892,-1,0,0,-556.308,-2004.3,2.94251,4.77666,40,0,0,0,0,''),
(466424,66106,870,892,-1,0,0,-517.282,-2011.94,1.64716,3.4564,40,0,0,0,0,''),
(466425,66106,870,892,-1,0,0,-502.821,-2066.9,2.30883,2.21547,40,0,0,0,0,''),
(466426,66106,870,892,-1,0,0,-500.035,-2031.55,1.49514,5.20784,40,0,0,0,0,''),
(466427,57119,870,892,-1,0,1,-490.886,-2019.33,4.31532,4.28971,40,0,0,0,0,''),
(466428,57119,870,892,-1,0,1,-482.619,-2041.32,3.13659,3.64725,40,0,0,0,0,''),
(466429,57119,870,892,-1,0,1,-511.058,-2083.17,2.88311,0.682372,40,0,0,0,0,''),
(466430,57119,870,892,-1,0,1,-512.971,-2018.99,1.44334,3.46033,40,0,0,0,0,''),
(466431,57119,870,892,-1,0,1,-510.495,-1999.02,3.66675,4.78137,40,0,0,0,0,''),
(466432,57119,870,892,-1,0,1,-565.938,-1978.04,2.27638,3.7415,40,0,0,0,0,''),
(466433,59022,870,891,-1,0,0,-187.384,-2333.85,35.9101,3.08923,60,0,0,0,33536,''),
(466434,55196,870,891,-1,0,0,-183.592,-2331.5,35.8489,2.79253,60,0,0,0,33536,'');
INSERT INTO `creature_addon` (`guid`,`mount`,`bytes1`,`bytes2`,`emote`,`aiAnimKit`,`auras`) VALUES
(466400,0,7,1,0,0,'103053'),
(466401,0,0,1,0,0,'103053'),
(466402,0,0,1,0,0,'103053'),
(466403,0,7,1,0,0,NULL),
(466408,0,0,1,0,0,'130082'),
(466409,0,0,1,0,0,'130082'),
(466410,0,0,1,0,0,'130082'),
(466411,0,0,1,0,0,'130082'),
(466412,0,0,1,0,0,'130082'),
(466413,0,0,1,0,0,'130082'),
(466433,0,65539,1,0,0,NULL),
(466434,0,65537,1,0,0,NULL);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304700 AND 304706;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304700,215122,870,892,-1,-571.583,-2058.54,-6.02705,0,0,0,0,1,30,255,1,''),
(304701,215123,870,892,-1,-569.42,-2058.24,-12.2803,0.822059,0,0,0.399553,0.91671,30,255,1,''),
(304702,215123,870,892,-1,-570.957,-2059.97,-12.8563,0.800619,0,0,0.389703,0.92094,30,255,1,''),
(304703,215123,870,892,-1,-572.184,-2057.73,-10.6828,1.7896,0,0,0.780084,0.625675,30,255,1,''),
(304704,210674,870,891,-1,-183.283,-2331.68,35.8282,3.01941,0,0,0.998135,0.061053,30,255,1,''),
(304705,210674,870,891,-1,-187.632,-2334.31,35.8943,1.91986,0,0,0.819151,0.573577,30,255,1,''),
(304706,210674,870,891,-1,-190.738,-2338.78,36.0573,6.02139,0,0,0.130524,-0.991445,30,255,1,'');
