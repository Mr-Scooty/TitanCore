-- Jade Forest - Thunder Hold sits on the base map after the crash.
-- Terrain 972 only replaces tile 30,35 at the Serpent's Heart. Keep
-- story phase 972, which is independent of the terrain with the same ID.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=25 AND `SourceGroup`=0 AND `SourceEntry`=972 AND `Comment`='Jade Forest - Thunder Hold battlefield';
DELETE FROM `terrain_swap_defaults` WHERE `MapId`=870 AND `TerrainSwapMap`=972 AND `Comment`='Jade Forest - Thunder Hold battlefield';

UPDATE `creature` SET `terrainSwapMap`=-1 WHERE `map`=870 AND `terrainSwapMap`=972 AND (`guid` BETWEEN 465393 AND 465500 OR `guid` BETWEEN 468100 AND 468106);
UPDATE `gameobject` SET `terrainSwapMap`=-1 WHERE `map`=870 AND `terrainSwapMap`=972 AND `guid` BETWEEN 304121 AND 304125;
