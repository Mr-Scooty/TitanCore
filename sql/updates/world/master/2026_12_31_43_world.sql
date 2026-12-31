-- Jade Forest - the crash of Hellscream's Fist and layered story spawns

-- Terrain 1076 places the intact gunship over Thunder Hold. Map 870 has the wreck and its decks.
UPDATE `creature` SET `PhaseId`=967 WHERE `map`=870 AND `terrainSwapMap`=1076 AND `PhaseId`=813;
UPDATE `gameobject` SET `PhaseId`=967 WHERE `map`=870 AND `terrainSwapMap`=1076 AND `PhaseId`=813;

-- Use cosmetic phases in the Jade Forest so story spawns do not hide the rest of the zone
UPDATE `phase_area` SET `PhaseId`=CASE `PhaseId`
    WHEN 823 THEN 969 WHEN 842 THEN 970 WHEN 862 THEN 971 WHEN 876 THEN 972 WHEN 891 THEN 973 END
WHERE `AreaId`=5785 AND `PhaseId` IN (823,842,862,876,891);
UPDATE `conditions` SET `SourceGroup`=CASE `SourceGroup`
    WHEN 823 THEN 969 WHEN 842 THEN 970 WHEN 862 THEN 971 WHEN 876 THEN 972 WHEN 891 THEN 973 END
WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=5785 AND `SourceGroup` IN (823,842,862,876,891);
UPDATE `creature` SET `PhaseId`=CASE `PhaseId`
    WHEN 823 THEN 969 WHEN 842 THEN 970 WHEN 862 THEN 971 WHEN 876 THEN 972 WHEN 891 THEN 973 END
WHERE `map`=870 AND `PhaseId` IN (823,842,862,876,891);
UPDATE `gameobject` SET `PhaseId`=CASE `PhaseId`
    WHEN 823 THEN 969 WHEN 842 THEN 970 WHEN 862 THEN 971 WHEN 876 THEN 972 WHEN 891 THEN 973 END
WHERE `map`=870 AND `PhaseId` IN (823,842,862,876,891);

-- The burning wreck and the hozen hanging from it
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (66916);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(66916,46598,1,0);
DELETE FROM `vehicle_template_accessory` WHERE (`entry`,`accessory_entry`,`seat_id`) IN ((66916,66917,0));
INSERT INTO `vehicle_template_accessory` (`entry`,`accessory_entry`,`seat_id`,`minion`,`description`,`summontype`,`summontimer`) VALUES
(66916,66917,0,1,'Hozen Groundpounder',6,30000);

-- Keep ground actors on the pier, the airstrip and Grookin Hill in build 26972
UPDATE `creature` SET `position_x`=-828,`position_y`=-1790,`position_z`=5.47 WHERE `guid`=465606 AND `id`=66300;
UPDATE `creature` SET `position_z`=341.29 WHERE `guid`=466352 AND `id`=55180;
UPDATE `creature` SET `position_z`=359.79 WHERE `guid`=467873 AND `id`=59713;

-- Visibility and terrain
DELETE FROM `terrain_swap_defaults` WHERE (`MapId`,`TerrainSwapMap`) IN ((870,1076));
INSERT INTO `terrain_swap_defaults` (`MapId`,`TerrainSwapMap`,`Comment`) VALUES
(870,1076,'Jade Forest - Hellscream''s Fist before Captain Doren''s attack');
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,967));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,967,'Jade Forest - Hellscream''s Fist in the air');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=25 AND `SourceGroup`=0 AND `SourceEntry` IN (1076);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=967 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(25,0,1076,0,6,67,0,0,'Jade Forest - Hellscream''s Fist before Captain Doren''s attack'),
(25,0,1076,0,47,29690,74,0,'Jade Forest - Hellscream''s Fist before Captain Doren''s attack'),
(25,0,1076,0,47,31769,66,1,'Jade Forest - Hellscream''s Fist before Captain Doren''s attack'),
(26,967,5785,0,6,67,0,0,'Jade Forest - Hellscream''s Fist in the air'),
(26,967,5785,0,47,29690,74,0,'Jade Forest - Hellscream''s Fist in the air'),
(26,967,5785,0,47,31769,66,1,'Jade Forest - Hellscream''s Fist in the air');

-- Creature interactions
UPDATE `creature_template` SET `InhabitType`=4 WHERE `Entry` IN (66916);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 468090 AND 468096;
DELETE FROM `creature` WHERE `guid` BETWEEN 468090 AND 468096;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(468090,62545,870,872,-1,0,0,2777.28,-499.797,232.603,0,60,0,0,0,0,''),
(468091,62545,870,872,-1,0,0,2747.41,-532.712,258.516,0,60,0,0,0,0,''),
(468092,66916,870,872,-1,0,0,2796.46,-503.523,239.456,3.01218,35,0,0,0,0,''),
(468093,66916,870,872,-1,0,0,2790.61,-541.884,250.247,0,35,0,0,0,0,''),
(468094,66916,870,872,-1,0,0,2799.88,-527.781,243.959,3.01218,35,0,0,0,0,''),
(468095,66916,870,872,-1,0,0,2784.82,-536.106,277.499,5.64918,35,0,0,0,0,''),
(468096,66916,870,872,-1,0,0,2799.46,-501.49,257.819,3.01218,35,0,0,0,0,'');
INSERT INTO `creature_addon` (`guid`,`mount`,`bytes1`,`bytes2`,`emote`,`aiAnimKit`,`auras`) VALUES
(468090,0,0,1,0,0,'103159'),
(468091,0,0,1,0,0,'103159'),
(468092,0,50331648,1,0,0,NULL),
(468093,0,50331648,1,0,0,NULL),
(468094,0,50331648,1,0,0,NULL),
(468095,0,50331648,1,0,0,NULL),
(468096,0,50331648,1,0,0,NULL);
