-- The two solo scenarios have no ordinary entrance trigger. Their
-- entrance locations are WorldSafeLocs 5481 and 5280 respectively.
DELETE FROM `lfg_dungeon_template` WHERE `dungeonId` IN (1248,1347);
INSERT INTO `lfg_dungeon_template` (`dungeonId`,`name`,`position_x`,`position_y`,`position_z`,`orientation`) VALUES
(1248,'Secrets of Ulduar',1498.5,-24,421,6.216863),
(1347,'Karazhan - Quest for the Pillars',1707.53,2277.37,49.801,0.711642);

-- Recollections restore Dalaran above Karazhan for the duration of
-- that chapter, including visitors who already finished quest 44184.
-- A completed recollection must not leave a second city over the pass.
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (5829);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,5829,'Deadwind Pass - Dalaran over Karazhan');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (5829);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,5829,41,0,8,44663,0,1,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,0,8,44184,0,1,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,0,27,98,3,0,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,1,47,40717,74,0,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,1,8,40755,0,1,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,2,47,44182,74,0,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,2,8,44500,0,1,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,3,47,44184,10,0,'Deadwind Pass - Dalaran over Karazhan'),
(26,5829,41,4,47,44663,10,0,'Deadwind Pass - Dalaran over Karazhan');
