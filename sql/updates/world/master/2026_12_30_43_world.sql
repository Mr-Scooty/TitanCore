-- Both versions of Dalaran have their own WorldSafeLocs in build 26972.
-- Leave Morgan's Plot (36) in place for the ground beneath the flying city.
DELETE FROM `graveyard_zone` WHERE (`ID`,`GhostZone`) IN ((5223,7502),(5734,41));
INSERT INTO `graveyard_zone` (`ID`,`GhostZone`,`Faction`,`Comment`) VALUES
(5223,7502,0,'Dalaran - Broken Isles'),
(5734,41,0,'Dalaran - Deadwind Pass');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=27 AND `SourceEntry`=5734;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(27,5734,26,5829,'Dalaran - Only release above Deadwind Pass while the city is present');

-- The healer in the Broken Isles serves the arrival phase as well as the
-- regular city. The healer over Karazhan shares the phase of its floor.
DELETE FROM `creature` WHERE `guid` IN (461653,461654) AND `id`=6491;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseUseFlags`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(461653,6491,1220,7502,7502,'0',1,0,-699.821,4490.35,729.58,4.10309,600),
(461654,6491,0,41,7881,'0',0,5829,-10964.6,-1997.83,740.165,0.637691,600);
