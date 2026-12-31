-- Jade Forest - Lay of the Land - the twin shrines, Dook Ookem and the Cave of Words
DELETE FROM `quest_template_addon` WHERE `ID` IN (31121,31132);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(31121,29822,0,0,0),
(31132,31121,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_lay_of_the_land' WHERE `ID` IN (29822);

-- The hozen camp and the spectators around Dook's ring
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (62536);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(62536,46598,1,0);
DELETE FROM `vehicle_template_accessory` WHERE (`entry`,`accessory_entry`,`seat_id`) IN ((62536,62537,0));
INSERT INTO `vehicle_template_accessory` (`entry`,`accessory_entry`,`seat_id`,`minion`,`description`,`summontype`,`summontimer`) VALUES
(62536,62537,0,1,'Hozen Dangler',6,30000);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (62537);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(62537,0,0,0,100,4000,6000,14000,18000,11,115041,0,2,'Hozen Dangler - In combat - Cast Hozen Strike');
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55622,55768,63513,63514,63515);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(63513,80,90),
(63514,80,90),
(63515,80,90),
(55622,80,90),
(55768,80,90);
DELETE FROM `creature_text` WHERE (`CreatureID`,`GroupID`) IN ((55622,0),(63513,0),(63513,1),(63513,2),(63514,0),(63514,1));
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`Sound`,`BroadcastTextId`,`comment`) VALUES
(55622,0,0,'Florkun wikket! I''ll shove your nibs into your horker!',12,100,0,54161,'Jade Forest'),
(55622,0,1,'I''ll blikker yer nook, then hork ya clean, wikket!',12,100,0,54162,'Jade Forest'),
(63513,0,0,'Ook''em!',12,100,0,63357,'Jade Forest'),
(63513,1,0,'Gork''em big Dook!',12,100,0,63354,'Jade Forest'),
(63513,2,0,'Wikket ooked the big Dook!?',12,100,0,63355,'Jade Forest'),
(63514,0,0,'Wikket gunna get grooked!',12,100,0,63356,'Jade Forest'),
(63514,1,0,'Wikket big hozen grooker!',12,100,0,63359,'Jade Forest');
UPDATE `creature_text` SET `Type`=14 WHERE (`CreatureID`=63513 AND `GroupID`<=2) OR (`CreatureID`=63514 AND `GroupID`<=1);

-- Dook's death sets the original tracking flag and makes the Forest Hozen unfriendly
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((123984,'spell_jade_forest_hozen'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123984,'spell_jade_forest_hozen');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (124001);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,124001,0,31,3,55555,'Jade Forest - Hozen-Slayer'),
(13,1,124001,1,31,3,63513,'Jade Forest - Hozen-Slayer'),
(13,1,124001,2,31,3,63514,'Jade Forest - Hozen-Slayer'),
(13,1,124001,3,31,3,62537,'Jade Forest - Hozen-Slayer'),
(13,1,124001,4,31,3,58943,'Jade Forest - Hozen-Slayer'),
(13,1,124001,5,31,3,58945,'Jade Forest - Hozen-Slayer');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((124001,'spell_jade_hozen_slayer'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(124001,'spell_jade_hozen_slayer');
DELETE FROM `spell_area` WHERE (`spell`,`area`,`quest_start`) IN ((124013,5785,31195));
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`) VALUES
(124013,5785,31195,29879);
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((123932,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(123932,0,870,2236,-485,368.99);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,936),(5785,937));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,936,'Lay of the Land - the shrines and the hozen camp'),
(5785,937,'Cave of Words - the visiting Lorewalker');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=936 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=937 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,936,5785,0,6,67,0,0,'Lay of the Land - the shrines and the hozen camp'),
(26,936,5785,0,47,29822,10,0,'Lay of the Land - the shrines and the hozen camp'),
(26,937,5785,0,6,67,0,0,'Cave of Words - the visiting Lorewalker'),
(26,937,5785,0,47,29822,74,0,'Cave of Words - the visiting Lorewalker'),
(26,937,5785,0,47,31132,74,1,'Cave of Words - the visiting Lorewalker');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_lay_of_the_land',`flags_extra`=128 WHERE `Entry` IN (63058,63059);
UPDATE `creature_template` SET `InhabitType`=4 WHERE `Entry` IN (62536);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `Entry` IN (62537);
UPDATE `creature_template` SET `ScriptName`='npc_jade_dook_ookem' WHERE `Entry` IN (55622);
UPDATE `creature_template` SET `ScriptName`='npc_jade_cho_dook' WHERE `Entry` IN (63515);
UPDATE `creature_template` SET `ScriptName`='npc_jade_cave_of_words' WHERE `Entry` IN (55768);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467510 AND 467527;
DELETE FROM `creature` WHERE `guid` BETWEEN 467510 AND 467527;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467510,63058,870,936,-1,0,0,2351.08,-784.411,415.654,0,60,0,0,0,0,''),
(467511,63059,870,936,-1,0,0,2147.79,-376.505,392.233,0,60,0,0,0,0,''),
(467512,55622,870,936,-1,0,1,2241.42,-489.981,368.623,0.062228,45,0,0,0,0,''),
(467513,55555,870,936,-1,0,1,2295.01,-521.576,355.132,-2.40115,60,0,0,0,0,''),
(467514,55555,870,936,-1,0,1,2270.19,-467.51,379.701,4.4921,60,0,0,0,0,''),
(467515,55555,870,936,-1,0,1,2253.12,-440.625,371.064,0.042946,60,0,0,0,0,''),
(467516,62536,870,936,-1,0,0,2252.3,-515.698,378.457,5.11315,60,0,0,0,0,''),
(467517,62536,870,936,-1,0,0,2264.07,-473.576,381.585,3.74703,60,0,0,0,0,''),
(467518,62536,870,936,-1,0,0,2261.68,-467.667,389.691,3.74703,60,0,0,0,0,''),
(467519,62536,870,936,-1,0,0,2262.7,-481.521,388.468,3.44319,60,0,0,0,0,''),
(467520,62536,870,936,-1,0,0,2252.07,-457.538,378.259,1.05278,60,0,0,0,0,''),
(467521,62536,870,936,-1,0,0,2226.33,-511.521,382.024,0.598319,60,0,0,0,0,''),
(467522,62536,870,936,-1,0,0,2227.58,-513.083,389.024,0.397649,60,0,0,0,0,''),
(467523,62536,870,936,-1,0,0,2221.95,-471.109,379.515,5.57251,60,0,0,0,0,''),
(467524,63513,870,936,-1,0,1,2237,-497,368.96,0.9,60,0,0,0,33536,''),
(467525,63513,870,936,-1,0,1,2247,-483,368.8,4.1,60,0,0,0,33536,''),
(467526,63514,870,936,-1,0,1,2233,-481,369.32,5.4,60,0,0,0,33536,''),
(467527,55768,870,937,-1,0,0,2130.74,-474.679,393.012,0.506145,60,0,0,0,33536,'');
INSERT INTO `creature_addon` (`guid`,`mount`,`bytes1`,`bytes2`,`emote`,`aiAnimKit`,`auras`) VALUES
(467527,0,1,1,0,0,NULL);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304960 AND 304967;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304960,212964,870,0,-1,2364.62,-770.608,414.462,5.68105,0,0,0.29654,-0.95502,30,255,1,''),
(304961,212965,870,0,-1,2367.91,-773.41,414.372,2.41728,0,0,0.935135,0.354292,30,255,1,''),
(304962,212966,870,0,-1,2148.07,-379.446,392.129,2.1293,0,0,0.874619,0.48481,30,255,1,''),
(304963,212967,870,0,-1,2144.52,-377.42,392.099,5.42798,0,0,0.414691,-0.909963,30,255,1,''),
(304964,212190,870,0,-1,2274.33,-609.695,360.985,3.04097,0,0,0.998735,0.05029,30,255,1,''),
(304965,212191,870,0,-1,2332.91,-496.67,346.216,1.26746,0,0,0.592155,0.805824,30,255,1,''),
(304966,212192,870,0,-1,2242.3,-470.542,370.583,4.25003,0,0,0.850312,-0.526279,30,255,1,''),
(304967,212193,870,0,-1,2385.66,-426.302,339.966,4.9265,0,0,0.627503,-0.778614,30,255,1,'');
