-- Jade Forest - White Pawn and the Den of Sorrow
DELETE FROM `quest_template_addon` WHERE `ID` IN (29898,29899,29900,29901);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29898,29890,0,-29898,0),
(29899,29890,0,-29898,0),
(29900,29890,0,-29898,0),
(29901,29898,0,-29905,0);

-- Reward spell 106172 starts Anduin's Decision once all three errands are done. Ren can offer it again.
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN ((56432,29901));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(56432,29901);
UPDATE `quest_template` SET `RewardNextQuest`=0 WHERE `ID` IN (29901);

-- The four original goober spells 106063-106066 are absent from build 26972
UPDATE `gameobject_template` SET `Data10`=0,`Data1`=29898,`ScriptName`='go_jade_sacred_waters' WHERE `Entry` IN (209885,209888,209889,209890);
DELETE FROM `spell_area` WHERE (`spell`,`area`,`quest_start`) IN ((106077,5954,29898));
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`) VALUES
(106077,5954,29898,10);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((106077,'spell_jade_summon_anduin'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(106077,'spell_jade_summon_anduin');
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (56434,56442,56461,56463,60286);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56434,80,90),
(56461,80,90),
(56442,80,90),
(56463,80,90),
(60286,80,90);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,924),(5785,927),(5785,928),(5785,929));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,924,'Den of Sorrow - the Whitepaws'),
(5785,927,'Den of Sorrow - Anduin at the camp'),
(5785,928,'Den of Sorrow - the sacred bowls'),
(5785,929,'Den of Sorrow - Song of the Vale');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=924 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=927 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=928 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=929 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,924,5785,0,6,469,0,0,'Den of Sorrow - the Whitepaws'),
(26,924,5785,0,47,29890,2,0,'Den of Sorrow - the Whitepaws'),
(26,924,5785,1,6,469,0,0,'Den of Sorrow - the Whitepaws'),
(26,924,5785,1,8,29890,0,0,'Den of Sorrow - the Whitepaws'),
(26,924,5785,1,47,29901,66,1,'Den of Sorrow - the Whitepaws'),
(26,927,5785,0,6,469,0,0,'Den of Sorrow - Anduin at the camp'),
(26,927,5785,0,47,29890,2,0,'Den of Sorrow - Anduin at the camp'),
(26,927,5785,0,47,29898,10,1,'Den of Sorrow - Anduin at the camp'),
(26,927,5785,1,6,469,0,0,'Den of Sorrow - Anduin at the camp'),
(26,927,5785,1,8,29890,0,0,'Den of Sorrow - Anduin at the camp'),
(26,927,5785,1,47,29901,66,1,'Den of Sorrow - Anduin at the camp'),
(26,927,5785,1,47,29898,10,1,'Den of Sorrow - Anduin at the camp'),
(26,928,5785,0,6,469,0,0,'Den of Sorrow - the sacred bowls'),
(26,928,5785,0,47,29898,10,0,'Den of Sorrow - the sacred bowls'),
(26,929,5785,0,6,469,0,0,'Den of Sorrow - Song of the Vale'),
(26,929,5785,0,47,29900,10,0,'Den of Sorrow - Song of the Vale');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_anduin_follower' WHERE `Entry` IN (56461);
UPDATE `creature_template` SET `ScriptName`='npc_jade_spirit_guardian' WHERE `Entry` IN (56444,56441);
UPDATE `creature_template` SET `ScriptName`='npc_jade_deep_corruption',`faction`=14,`unit_flags`=33555202 WHERE `Entry` IN (60286);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467300 AND 467331;
DELETE FROM `creature` WHERE `guid` BETWEEN 467300 AND 467331;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467300,56434,870,927,-1,0,0,-37.2326,-3150.47,86.2455,4.06,60,0,0,0,33536,''),
(467301,56432,870,924,-1,0,0,-37.7396,-3155.66,86.2455,2.68,60,0,0,0,33536,''),
(467302,56433,870,924,-1,0,0,-42.5729,-3155.85,86.2455,0.16,60,0,0,0,33536,''),
(467303,56444,870,0,-1,0,0,-133.334,-3245.63,66.9324,1.75454,60,0,0,0,0,''),
(467304,56444,870,0,-1,0,0,-149.279,-3286.18,75.3146,4.25571,60,0,0,0,0,''),
(467305,56444,870,0,-1,0,0,-141.95,-3301.15,74.8256,3.12826,60,0,0,0,0,''),
(467306,56444,870,0,-1,0,0,-151.605,-3250.71,65.4844,4.65026,60,0,0,0,0,''),
(467307,56444,870,0,-1,0,0,-206.412,-3241.73,57.5303,6.09152,60,0,0,0,0,''),
(467308,56444,870,0,-1,0,0,-153.387,-3235,66.0362,3.59018,60,0,0,0,0,''),
(467309,56444,870,0,-1,0,0,-187.247,-3271.83,57.6645,5.13131,60,0,0,0,0,''),
(467310,56444,870,0,-1,0,0,-195.788,-3257.4,57.727,1.40932,60,0,0,0,0,''),
(467311,56444,870,0,-1,0,0,-174.605,-3203.77,51.2457,3.19775,60,0,0,0,0,''),
(467312,56444,870,0,-1,0,0,-157.456,-3164.21,47.4534,2.78147,60,0,0,0,0,''),
(467313,56444,870,0,-1,0,0,-130.164,-3160.07,47.9436,3.14357,60,0,0,0,0,''),
(467314,56444,870,0,-1,0,0,-175.762,-3143.47,47.2666,4.49081,60,0,0,0,0,''),
(467315,56444,870,0,-1,0,0,-207.758,-3154.5,42.7895,3.04427,60,0,0,0,0,''),
(467316,56444,870,0,-1,0,0,-203.006,-3228.38,57.2307,5.83724,60,0,0,0,0,''),
(467317,56444,870,0,-1,0,0,-130.939,-3128.87,42.3885,-0.149685,60,0,0,0,0,''),
(467318,56444,870,0,-1,0,0,-194.437,-3167.67,47.6744,5.55329,60,0,0,0,0,''),
(467319,56444,870,0,-1,0,0,-196.516,-3128.22,39.4779,4.43069,60,0,0,0,0,''),
(467320,56444,870,0,-1,0,0,-229.437,-3149.13,40.2412,2.56923,60,0,0,0,0,''),
(467321,56444,870,0,-1,0,0,-154.661,-3109.11,36.9859,3.12979,60,0,0,0,0,''),
(467322,56444,870,0,-1,0,0,-179.729,-3106.51,37.283,2.64672,60,0,0,0,0,''),
(467323,56444,870,0,-1,0,0,-128.899,-3078.34,29.814,3.66102,60,0,0,0,0,''),
(467324,56444,870,0,-1,0,0,-82.012,-3083.41,32.2328,2.7545,60,0,0,0,0,''),
(467325,56444,870,0,-1,0,0,-181.594,-3086.57,35.792,2.00709,60,0,0,0,0,''),
(467326,56444,870,0,-1,0,0,-104.391,-3087.32,27.6659,4.26473,60,0,0,0,0,''),
(467327,56444,870,0,-1,0,0,-155.649,-3088.16,34.8308,0.35269,60,0,0,0,0,''),
(467328,56444,870,0,-1,0,0,-291.779,-3210.54,36.8781,4.37566,60,0,0,0,0,''),
(467329,56444,870,0,-1,0,0,-290.094,-3244.17,52.759,5.44798,60,0,0,0,0,''),
(467330,56444,870,0,-1,0,0,-285.646,-3161.34,32.3378,1.85768,60,0,0,0,0,''),
(467331,56441,870,0,-1,0,0,-73.15,-3212.8,81.54,2.54,60,0,0,0,0,'');
INSERT INTO `creature_addon` (`guid`,`mount`,`bytes1`,`bytes2`,`emote`,`aiAnimKit`,`auras`) VALUES
(467301,0,3,1,0,0,NULL);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304940 AND 304944;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304940,209885,870,928,-1,-168.085,-3215.41,51.1463,6.24828,0,0,0.017452,-0.999848,30,255,1,''),
(304941,209888,870,928,-1,-145.983,-3245.77,66.2175,6.21337,0,0,0.034901,-0.999391,30,255,1,''),
(304942,209889,870,928,-1,-158.09,-3299.22,74.5568,0,0,0,0,1,30,255,1,''),
(304943,209890,870,928,-1,-71.1753,-3186.82,81.0681,0,0,0,0,1,30,255,1,''),
(304944,209582,870,929,-1,-96.2222,-3190.66,93.3752,4.79649,0,0,0.676756,-0.736207,5,255,1,'');
