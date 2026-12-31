-- Jade Forest - Let Them Burn and Carp Diem
DELETE FROM `quest_template_addon` WHERE `ID` IN (29901,29905,29906,29922);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29905,29904,0,-29905,0),
(29906,29904,0,-29905,0),
(29901,0,0,-29905,0),
(29922,29905,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_slingtail_assault' WHERE `ID` IN (29905,29906);

-- The Pearlfin strike team follows players as far as the pits
DELETE FROM `spell_area` WHERE (`spell`,`area`,`quest_start`) IN ((106783,5872,29905),(106783,5872,29906),(106783,5934,29905),(106783,5934,29906),(106783,5935,29905),(106783,5935,29906));
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`) VALUES
(106783,5935,29905,10),
(106783,5934,29905,10),
(106783,5872,29905,10),
(106783,5935,29906,10),
(106783,5934,29906,10),
(106783,5872,29906,10);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((106783,'spell_jade_training'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(106783,'spell_jade_training');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (61760,55461);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(61760,0,0,0,100,2000,4000,10000,14000,11,115065,0,2,'Slingtail Recruit - In combat - Cast Mudseer''s Chant'),
(55461,0,0,0,100,2000,4000,10000,14000,11,114152,0,2,'Grookin Reinforcement - In combat - Cast Throw Grenade');

-- Chief Gukgut's attacks target the accompanying jinyu
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((114143,'spell_jade_banana_barrage'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(114143,'spell_jade_banana_barrage');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (114140,114149);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,114140,0,31,3,56725,'Jade Forest - Monkey Tantrum - Pearlfin allies'),
(13,1,114140,1,31,3,56726,'Jade Forest - Monkey Tantrum - Pearlfin allies'),
(13,1,114140,2,31,3,56727,'Jade Forest - Monkey Tantrum - Pearlfin allies'),
(13,1,114140,3,31,3,56728,'Jade Forest - Monkey Tantrum - Pearlfin allies'),
(13,3,114149,0,31,3,56725,'Jade Forest - Slap Slap - Pearlfin allies'),
(13,3,114149,1,31,3,56726,'Jade Forest - Slap Slap - Pearlfin allies'),
(13,3,114149,2,31,3,56727,'Jade Forest - Slap Slap - Pearlfin allies'),
(13,3,114149,3,31,3,56728,'Jade Forest - Slap Slap - Pearlfin allies');

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,914),(5785,915));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,914,'Pearlfin Village - Elder Lusshan commands the defense'),
(5785,915,'Slingtail Pits - the reinforcements arrive');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=914 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=915 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,914,5785,0,6,469,0,0,'Pearlfin Village - Elder Lusshan commands the defense'),
(26,914,5785,0,8,29904,0,0,'Pearlfin Village - Elder Lusshan commands the defense'),
(26,915,5785,0,6,469,0,0,'Slingtail Pits - the reinforcements arrive'),
(26,915,5785,0,47,29905,10,0,'Slingtail Pits - the reinforcements arrive'),
(26,915,5785,1,6,469,0,0,'Slingtail Pits - the reinforcements arrive'),
(26,915,5785,1,47,29906,10,0,'Slingtail Pits - the reinforcements arrive');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_adept' WHERE `Entry` IN (56725,56726,56727,56728);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `Entry` IN (61760,55461);
UPDATE `creature_template` SET `ScriptName`='npc_jade_chief_gukgut' WHERE `Entry` IN (54868);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467150 AND 467172;
DELETE FROM `creature` WHERE `guid` BETWEEN 467150 AND 467172;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467150,54960,870,914,-1,0,1,-140.3,-2661.6,1.77,4.1,60,0,0,0,33536,''),
(467151,55461,870,915,-1,0,1,-93.48,-2374.92,33.7056,3.34224,40,0,0,0,0,''),
(467152,55461,870,915,-1,0,1,-58.0736,-2309.25,34.1203,4.22895,40,0,0,0,0,''),
(467153,55461,870,915,-1,0,1,-6.49316,-2369.13,28.3884,3.02337,40,0,0,0,0,''),
(467154,55461,870,915,-1,0,1,-21.9739,-2419.81,27.7767,3.6886,40,0,0,0,0,''),
(467155,55461,870,915,-1,0,1,-85.123,-2443.71,25.6645,1.2303,40,0,0,0,0,''),
(467156,55461,870,915,-1,0,1,-111.957,-2419.8,29.2208,1.57587,40,0,0,0,0,''),
(467157,55461,870,915,-1,0,1,-118.969,-2369.79,33.0376,3.74829,40,0,0,0,0,''),
(467158,55461,870,915,-1,0,1,-110.377,-2389.16,32.3006,3.19066,40,0,0,0,0,''),
(467159,55461,870,915,-1,0,1,-45.2531,-2375.39,33.6202,3.05478,40,0,0,0,0,''),
(467160,55461,870,915,-1,0,1,-29.3688,-2363.49,33.4153,4.98844,40,0,0,0,0,''),
(467161,55461,870,915,-1,0,1,-41.1661,-2405.71,34.2425,0.442554,40,0,0,0,0,''),
(467162,55461,870,915,-1,0,1,-20.9421,-2331.23,27.9649,4.80779,40,0,0,0,0,''),
(467163,55461,870,915,-1,0,1,-100.353,-2352.59,33.4118,0.38286,40,0,0,0,0,''),
(467164,61760,870,915,-1,0,1,-89.8674,-2416.68,31.8829,4.58018,40,0,0,0,0,''),
(467165,61760,870,915,-1,0,1,-141.711,-2335.14,31.759,4.60923,40,0,0,0,0,''),
(467166,61760,870,915,-1,0,1,-73.3931,-2334,33.6075,6.07929,40,0,0,0,0,''),
(467167,61760,870,915,-1,0,1,-71.2507,-2318.92,32.8237,2.20749,40,0,0,0,0,''),
(467168,61760,870,915,-1,0,1,-60.0257,-2386.31,35.076,2.06512,40,0,0,0,0,''),
(467169,61760,870,915,-1,0,1,-49.994,-2334.39,33.4134,3.8841,40,0,0,0,0,''),
(467170,61760,870,915,-1,0,1,-127.101,-2388.75,30.5461,5.03178,40,0,0,0,0,''),
(467171,61760,870,915,-1,0,1,-89.8674,-2430.65,26.2586,0.350022,40,0,0,0,0,''),
(467172,54868,870,915,-1,0,0,-74.0,-2367.0,28.1,4.35,55,0,0,0,0,'');
