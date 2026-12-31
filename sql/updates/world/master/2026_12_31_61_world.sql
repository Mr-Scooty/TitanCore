-- Jade Forest - the expeditions pass the intact Serpent's Heart on their
-- way to Dawn's Blossom. The base tile is the aftermath of the battle.
-- Terrain 972 only covers that tile. The independent story phase with
-- the same ID is used at Thunder Hold.
DELETE FROM `terrain_swap_defaults` WHERE `MapId`=870 AND `TerrainSwapMap`=972;
INSERT INTO `terrain_swap_defaults` (`MapId`,`TerrainSwapMap`,`Comment`) VALUES
(870,972,'Jade Forest - the Serpent''s Heart before the battle');

-- Placing the heirloom in Last Piece of the Puzzle triggers the battle.
-- Check both faction versions and characters already on The Seal is Broken.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=25 AND `SourceGroup`=0 AND `SourceEntry`=972
    AND `ConditionTypeOrReference`=47 AND `ConditionValue1` IN (30485,31362,31303);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(25,972,47,30485,66,1,'Serpent''s Heart - before the Horde places the heirloom'),
(25,972,47,31362,66,1,'Serpent''s Heart - before the Alliance places the heirloom'),
(25,972,47,31303,74,1,'Serpent''s Heart - before The Seal is Broken');
