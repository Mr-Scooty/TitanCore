-- Jade Forest - Borrowed Brew and A Visit with Lorewalker Cho
DELETE FROM `quest_template_addon` WHERE `ID` IN (29889,29890,29891,29892,29893,31130);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(29889,29888,0,0,0),
(31130,29889,0,0,0),
(29891,31130,0,-29891,0),
(29892,31130,0,-29891,0),
(29893,31130,0,-29891,1),
(29890,29891,0,0,0);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_visit' WHERE `ID` IN (29889,31130);

-- The quest bottle and the drinkable bottle share the table
UPDATE `gameobject_template` SET `ScriptName`='go_jade_dream_brew' WHERE `Entry` IN (209847);
UPDATE `scene_template` SET `ScriptName`='scene_jade_dream_brew' WHERE `SceneId`=35 AND `ScriptPackageID`=186;

-- The garden - visibility spells switch between the before and after models
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (61218,64262);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(64262,80,90),
(61218,80,90);
UPDATE `gameobject_template` SET `ScriptName`='go_jade_cho_garden' WHERE `Entry` IN (211659,211661,213191);
DELETE FROM `gameobject_addon` WHERE `guid` IN (304922,304923,304925,304926,304927,304928);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES
(304922,28,1000),
(304923,22,1000),
(304925,27,1000),
(304926,23,1000),
(304927,26,1000),
(304928,24,1000);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((123303,'spell_jade_cho_errand'),(123346,'spell_jade_cho_errand'),(123945,'spell_jade_cho_errand'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123303,'spell_jade_cho_errand'),
(123346,'spell_jade_cho_errand'),
(123945,'spell_jade_cho_errand');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((123303,'spell_jade_cho_activity'),(123346,'spell_jade_cho_activity'),(123371,'spell_jade_cho_activity'),(123923,'spell_jade_cho_activity'),(123924,'spell_jade_cho_activity'),(123945,'spell_jade_cho_activity'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123303,'spell_jade_cho_activity'),
(123346,'spell_jade_cho_activity'),
(123945,'spell_jade_cho_activity'),
(123371,'spell_jade_cho_activity'),
(123923,'spell_jade_cho_activity'),
(123924,'spell_jade_cho_activity');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((123331,'spell_jade_summon_cho'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123331,'spell_jade_summon_cho');
DELETE FROM `spell_area` WHERE (`spell`,`area`,`quest_start`) IN ((123331,5940,31130));
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`) VALUES
(123331,5940,31130,10);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,916),(5785,917),(5785,918),(5785,921),(5785,922));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,916,'Dreamer''s Pavilion - Mouthwatering Brew'),
(5785,917,'Dreamer''s Pavilion - Cho greets the visitor'),
(5785,918,'Dreamer''s Pavilion - Cho''s garden'),
(5785,921,'Dreamer''s Pavilion - the paintings and topiary'),
(5785,922,'Dreamer''s Pavilion - the dream brew ingredients');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=916 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=917 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=918 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=921 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=922 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,916,5785,0,6,469,0,0,'Dreamer''s Pavilion - Mouthwatering Brew'),
(26,916,5785,0,8,29727,0,0,'Dreamer''s Pavilion - Mouthwatering Brew'),
(26,916,5785,0,8,29889,0,1,'Dreamer''s Pavilion - Mouthwatering Brew'),
(26,917,5785,0,6,469,0,0,'Dreamer''s Pavilion - Cho greets the visitor'),
(26,917,5785,0,47,29889,2,0,'Dreamer''s Pavilion - Cho greets the visitor'),
(26,917,5785,1,6,469,0,0,'Dreamer''s Pavilion - Cho greets the visitor'),
(26,917,5785,1,8,29889,0,0,'Dreamer''s Pavilion - Cho greets the visitor'),
(26,917,5785,1,47,31130,74,1,'Dreamer''s Pavilion - Cho greets the visitor'),
(26,918,5785,0,6,469,0,0,'Dreamer''s Pavilion - Cho''s garden'),
(26,918,5785,0,47,31130,10,0,'Dreamer''s Pavilion - Cho''s garden'),
(26,921,5785,0,6,469,0,0,'Dreamer''s Pavilion - the paintings and topiary'),
(26,921,5785,0,47,31130,74,0,'Dreamer''s Pavilion - the paintings and topiary'),
(26,921,5785,0,8,29890,0,1,'Dreamer''s Pavilion - the paintings and topiary'),
(26,922,5785,0,6,469,0,0,'Dreamer''s Pavilion - the dream brew ingredients'),
(26,922,5785,0,8,31130,0,0,'Dreamer''s Pavilion - the dream brew ingredients'),
(26,922,5785,0,8,29890,0,1,'Dreamer''s Pavilion - the dream brew ingredients');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_personal_cho' WHERE `Entry` IN (61218);
UPDATE `creature_template` SET `ScriptName`='npc_jade_exotic_crane' WHERE `Entry` IN (64262);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 467180 AND 467181;
DELETE FROM `creature` WHERE `guid` BETWEEN 467180 AND 467181;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(467180,54961,870,917,-1,0,0,-602.146,-2294.62,21.7185,5.16209,60,0,0,0,33536,''),
(467181,56287,870,922,-1,0,0,-565.939,-2302.01,18.4699,3.75399,60,0,0,0,33536,'');

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304920 AND 304928;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304920,209847,870,916,-1,-605.8,-2297.98,22.7762,0,0,0,0,1,30,255,1,''),
(304921,209845,870,916,-1,-606.896,-2298.64,22.832,0,0,0,0,1,30,255,1,''),
(304922,211659,870,918,-1,-580.877,-2298.77,17.6265,0,0,0,0,1,30,255,1,''),
(304923,211661,870,918,-1,-567.021,-2324.94,19.7276,5.52542,0,0,0.369883,-0.929079,30,255,1,''),
(304924,213191,870,918,-1,-599.205,-2320.74,18.3321,0,0,0,0,1,30,255,1,''),
(304925,211660,870,921,-1,-581.075,-2299.25,19.004,0,0,0,0,1,30,255,1,''),
(304926,213190,870,921,-1,-567.403,-2324.88,21.3242,2.36381,0,0,0.92533,0.379163,30,255,1,''),
(304927,212904,870,921,-1,-567.403,-2324.88,21.3242,2.36381,0,0,0.92533,0.379163,30,255,1,''),
(304928,213188,870,921,-1,-567.403,-2324.88,21.3242,2.36381,0,0,0.92533,0.379163,30,255,1,'');
