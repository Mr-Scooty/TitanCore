-- Jade Forest - Zin'Jun, the ancient statue and Konk's cave
DELETE FROM `quest_template_addon` WHERE `ID` IN (29743,29765,29804,31775,31776,31777,31778,31779,31999);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29765,31774,0,0,0),
(29804,29765,0,0,0),
(29743,31774,0,0,0),
(31775,29804,0,-31775,0),
(31776,29804,0,-31775,0),
(31777,29804,0,-31775,0),
(31778,29804,0,-31775,0),
(31779,31775,0,0,0),
(31999,31779,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_zinjun' WHERE `ID` IN (29765,29804);

-- Zin'Jun and the Hozen Groundpounders
UPDATE `creature` SET `PhaseId`=872 WHERE `map`=870 AND `id`=55403 AND `PhaseId`=813;
DELETE a FROM `creature_addon` a JOIN `creature` c ON a.`guid`=c.`guid` WHERE c.`id`=55403 AND c.`map`=870;
INSERT INTO `creature_addon` (`guid`,`bytes1`,`bytes2`,`auras`) SELECT `guid`,65544,1,'103617' FROM `creature` WHERE `id`=55403 AND `map`=870;
DELETE FROM `npc_text` WHERE `ID` IN (870000);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870000,1,53960);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53000,870000));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53000,870000);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53000,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53000,0,0,'Come with me, Zin''Jun, let''s find your missing... belongings.',53961,1,1);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55497,55509,61868,61869,65998,65999,66679,66681,66683,67153);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55497,80,90),
(67153,80,90),
(55509,80,90),
(65998,80,90),
(65999,80,90),
(66679,80,90),
(66681,80,90),
(66683,80,90),
(61868,80,90),
(61869,80,90);
DELETE FROM `creature_loot_template` WHERE (`Entry`,`Item`) IN ((55470,74160),(55470,74161),(55470,74162),(55470,74163),(66917,74160),(66917,74161),(66917,74162),(66917,74163));
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`MinCount`,`MaxCount`,`Comment`) VALUES
(55470,74160,12,1,1,1,'Jade Forest - Zin''Jun''s Rifle'),
(55470,74161,12,1,1,1,'Jade Forest - Zin''Jun''s Left Eye'),
(55470,74162,12,1,1,1,'Jade Forest - Zin''Jun''s Right Eye'),
(55470,74163,12,1,1,1,'Jade Forest - Snuff''s Corpse'),
(66917,74160,3,1,1,1,'Jade Forest - Zin''Jun''s Rifle'),
(66917,74161,6,1,1,1,'Jade Forest - Zin''Jun''s Left Eye'),
(66917,74162,6,1,1,1,'Jade Forest - Zin''Jun''s Right Eye'),
(66917,74163,7,1,1,1,'Jade Forest - Snuff''s Corpse');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (55470,66917,55509);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(55470,0,0,0,100,2000,4000,10000,14000,11,115006,0,1,'Hozen Groundpounder - In combat - Cast Hozen Rage'),
(55470,0,1,0,100,5000,7000,13000,17000,11,121484,0,1,'Hozen Groundpounder - In combat - Cast Ook''em'),
(66917,0,0,0,100,2000,4000,10000,14000,11,115006,0,1,'Hozen Groundpounder - In combat - Cast Hozen Rage'),
(66917,0,1,0,100,5000,7000,13000,17000,11,121484,0,1,'Hozen Groundpounder - In combat - Cast Ook''em'),
(55509,0,0,0,100,2000,4000,10000,14000,11,116831,0,2,'Konk - In combat - Cast Grookin''');

-- Monstrosity - sketch each part once, in any order
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((13123,18461),(13125,18462),(13126,18464),(13127,18465));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(13123,18461),
(13125,18462),
(13126,18464),
(13127,18465);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((13123,0),(13125,0),(13126,0),(13127,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(13123,0,0,'<Create a sketch of the statue piece.>',53792,1,1),
(13125,0,0,'<Create a sketch of the statue piece.>',53792,1,1),
(13126,0,0,'<Create a sketch of the statue piece.>',53792,1,1),
(13127,0,0,'<Create a sketch of the statue piece.>',53792,1,1);
UPDATE `gameobject_template` SET `ScriptName`='go_jade_statue' WHERE `Entry` IN (212182,212183,212184,212186);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,872),(5785,873),(5785,874),(5785,875));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,872,'Ascent of Swirling Winds - the Groundpounders'),
(5785,873,'Seein'' Red - Konk'),
(5785,874,'Seein'' Red - Nazgrim''s advance guard'),
(5785,875,'Monstrosity - sketches');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=872 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=873 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=874 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=875 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,872,5785,0,6,67,0,0,'Ascent of Swirling Winds - the Groundpounders'),
(26,872,5785,0,8,31769,0,0,'Ascent of Swirling Winds - the Groundpounders'),
(26,872,5785,0,8,29804,0,1,'Ascent of Swirling Winds - the Groundpounders'),
(26,873,5785,0,6,67,0,0,'Seein'' Red - Konk'),
(26,873,5785,0,47,29804,10,0,'Seein'' Red - Konk'),
(26,873,5785,0,48,264331,0,1,'Seein'' Red - Konk'),
(26,874,5785,0,6,67,0,0,'Seein'' Red - Nazgrim''s advance guard'),
(26,874,5785,0,48,264331,0,0,'Seein'' Red - Nazgrim''s advance guard'),
(26,874,5785,1,6,67,0,0,'Seein'' Red - Nazgrim''s advance guard'),
(26,874,5785,1,8,29804,0,0,'Seein'' Red - Nazgrim''s advance guard'),
(26,874,5785,1,8,31999,0,1,'Seein'' Red - Nazgrim''s advance guard'),
(26,875,5785,0,6,67,0,0,'Monstrosity - sketches'),
(26,875,5785,0,47,29743,10,0,'Monstrosity - sketches');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_zinjun' WHERE `Entry` IN (55403);
UPDATE `creature_template` SET `ScriptName`='npc_jade_zinjun_follower',`unit_flags`=768 WHERE `Entry` IN (55497,67153);
UPDATE `creature_template` SET `lootid`=55470,`AIName`='SmartAI' WHERE `Entry` IN (55470);
UPDATE `creature_template` SET `lootid`=66917,`AIName`='SmartAI' WHERE `Entry` IN (66917);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `Entry` IN (55509);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 466100 AND 466144;
DELETE FROM `creature` WHERE `guid` BETWEEN 466100 AND 466144;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(466100,55470,870,872,-1,0,1,2771.93,-513.941,270.165,0.86557,35,0,0,0,0,''),
(466101,55470,870,872,-1,0,1,2759.57,-482.19,260.406,5.23414,35,0,0,0,0,''),
(466102,55470,870,872,-1,0,1,2756.03,-520.639,278.92,4.43851,35,0,0,0,0,''),
(466103,55470,870,872,-1,0,1,2745.87,-513.922,279.812,2.17359,35,0,0,0,0,''),
(466104,55470,870,872,-1,0,1,2759.22,-506.217,276.237,2.26004,35,0,0,0,0,''),
(466105,55470,870,872,-1,0,1,2710.39,-549.348,296.086,1.69903,35,0,0,0,0,''),
(466106,55470,870,872,-1,0,1,2752.21,-512.986,246.208,6.0763,35,0,0,0,0,''),
(466107,55470,870,872,-1,0,1,2757.97,-508.54,243.088,5.40091,35,0,0,0,0,''),
(466108,66917,870,872,-1,0,0,2752.47,-528.705,277.07,4.43851,35,0,0,0,0,''),
(466109,55470,870,872,-1,0,1,2745.05,-503.983,267.603,2.55576,35,0,0,0,0,''),
(466110,55470,870,872,-1,0,1,2753.8,-484.247,232.67,1.47167,35,0,0,0,0,''),
(466111,55470,870,872,-1,0,1,2761.07,-514.582,265.493,4.86343,35,0,0,0,0,''),
(466112,55470,870,872,-1,0,1,2742.59,-495.465,244.24,1.23543,35,0,0,0,0,''),
(466113,55470,870,872,-1,0,1,2838.68,-595.686,249.161,4.04297,35,0,0,0,0,''),
(466114,55470,870,872,-1,0,1,2818.7,-616.911,257.332,5.72024,35,0,0,0,0,''),
(466115,55470,870,872,-1,0,1,2782.52,-677.778,272.96,3.76048,35,0,0,0,0,''),
(466116,55470,870,872,-1,0,1,2818.26,-655.58,259.948,4.75769,35,0,0,0,0,''),
(466117,55470,870,872,-1,0,1,2857.16,-616.708,248.74,1.79956,35,0,0,0,0,''),
(466118,55470,870,872,-1,0,1,2744.47,-569.662,274.342,6.2402,35,0,0,0,0,''),
(466119,55470,870,872,-1,0,1,2692.85,-647.899,293.303,5.10268,35,0,0,0,0,''),
(466120,55470,870,872,-1,0,1,2666.55,-620.398,306.418,2.57037,35,0,0,0,0,''),
(466121,55470,870,872,-1,0,1,2671.61,-612.764,304.783,1.92157,35,0,0,0,0,''),
(466122,55470,870,872,-1,0,1,2666.23,-565.275,310.859,2.3348,35,0,0,0,0,''),
(466123,55470,870,872,-1,0,1,2633.44,-666.449,315.404,0.715616,35,0,0,0,0,''),
(466124,55470,870,872,-1,0,1,2671.68,-675.034,300.1,4.88107,35,0,0,0,0,''),
(466125,55470,870,872,-1,0,1,2716.33,-585.88,287.8,3.65736,35,0,0,0,0,''),
(466126,55470,870,872,-1,0,1,2754.21,-672.115,275.468,1.53468,35,0,0,0,0,''),
(466127,55470,870,872,-1,0,1,2809.2,-602.103,254.546,4.72606,35,0,0,0,0,''),
(466128,55470,870,872,-1,0,1,2706.35,-690.124,293.944,0.573116,35,0,0,0,0,''),
(466129,55470,870,872,-1,0,1,2575.8,-688.708,339.95,1.4186,35,0,0,0,0,''),
(466130,55470,870,872,-1,0,1,2594.75,-663.164,331.602,5.17641,35,0,0,0,0,''),
(466131,55470,870,872,-1,0,1,2609.43,-629.846,326.866,0.705238,35,0,0,0,0,''),
(466132,55470,870,872,-1,0,1,2578.88,-688.986,338.49,0.214642,35,0,0,0,0,''),
(466133,55470,870,872,-1,0,1,2656.84,-722.778,308.175,3.19395,35,0,0,0,0,''),
(466134,55470,870,872,-1,0,1,2649.47,-745.814,312.829,1.1298,35,0,0,0,0,''),
(466135,55470,870,872,-1,0,1,2635.48,-737.42,313.741,0.834112,35,0,0,0,0,''),
(466136,55470,870,872,-1,0,1,2622.01,-704.33,320.118,0.771873,35,0,0,0,0,''),
(466137,55470,870,872,-1,0,1,2638.1,-721.377,310.63,0.213027,35,0,0,0,0,''),
(466138,55470,870,872,-1,0,1,2844.37,-544.961,242.005,3.34149,35,0,0,0,0,''),
(466139,55509,870,873,-1,0,1,2618.93,-777.688,316.851,0.928826,20,0,0,0,0,''),
(466140,66681,870,874,-1,0,0,2631.12,-731.03,314.959,0.093969,60,0,0,0,33536,''),
(466141,65998,870,874,-1,0,0,2638.64,-742.397,313.62,4.06097,60,0,0,0,33536,''),
(466142,66683,870,874,-1,0,0,2653.52,-722.468,308.896,2.24717,60,0,0,0,33536,''),
(466143,65999,870,874,-1,0,0,2632.52,-758.748,316.411,1.06856,60,0,0,0,33536,''),
(466144,66679,870,874,-1,0,1,2622.7,-765.6,319.3,0.7,60,0,0,0,33536,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304500 AND 304505;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304500,212181,870,813,-1,2835.46,-703.702,258.536,0.063352,0,0,0.031671,0.999498,30,255,1,''),
(304501,219095,870,813,-1,2836.53,-705.311,255.331,6.26292,0,0,0.010132,-0.999949,30,255,1,''),
(304502,212182,870,875,-1,2763.75,-587.09,261.266,5.24472,0,0,0.496214,-0.8682,30,255,1,''),
(304503,212183,870,875,-1,2656.64,-651.309,305.131,5.9254,0,0,0.17794,-0.984041,30,255,1,''),
(304504,212186,870,875,-1,2606.03,-640.602,326.613,0.479965,0,0,0.237686,0.971342,30,255,1,''),
(304505,212184,870,875,-1,2622,-536.679,325.66,6.27234,0,0,0.005423,-0.999985,30,255,1,'');
