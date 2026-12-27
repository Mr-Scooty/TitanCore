-- Show the same capital destinations as the Legion faction introductions.
-- Where Kings Walk still pointed to the old ruler. Saurfang's Blessing
-- had no POI in TDB 735.00.
UPDATE `quest_poi` SET `WorldMapAreaId`=301, `VerifiedBuild`=0
WHERE `QuestID`=13188 AND `ObjectiveIndex`=-1 AND `MapID`=0;
UPDATE `quest_poi_points` SET `X`=-8363, `Y`=233, `VerifiedBuild`=0
WHERE `QuestID`=13188 AND `Idx1`=0 AND `Idx2`=0;

DELETE FROM `quest_poi_points` WHERE `QuestID`=13189 AND `Idx1`=0;
DELETE FROM `quest_poi` WHERE `QuestID`=13189 AND `Idx1`=0;
INSERT INTO `quest_poi` (`QuestID`,`BlobIndex`,`Idx1`,`ObjectiveIndex`,`MapID`,`WorldMapAreaId`,`Flags`,`VerifiedBuild`) VALUES
(13189,0,0,-1,1,321,1,0);
INSERT INTO `quest_poi_points` (`QuestID`,`Idx1`,`Idx2`,`X`,`Y`,`VerifiedBuild`) VALUES
(13189,0,0,1670,-4343,0);

-- Mark the place where Darion accepts the hand-in after the scene at the chapel.
UPDATE `quest_poi_points` SET `X`=2259, `Y`=-5294, `VerifiedBuild`=0
WHERE `QuestID`=12801 AND `Idx1`=0 AND `Idx2`=0;

-- Match stationary quest givers on the island and in Grommash Hold.
-- Keep the separate objective polygons and escort destinations intact.
-- From Bad to Worse ends at Jojo by the wreck. A second marker pointed
-- back to the forest camp, where there is no turn-in.
DELETE FROM `quest_poi_points` WHERE `QuestID`=29665 AND `Idx1`=2;
DELETE FROM `quest_poi` WHERE `QuestID`=29665 AND `Idx1`=2 AND `ObjectiveIndex`=-1;
UPDATE `quest_poi_points` SET `X`=874, `Y`=4460, `VerifiedBuild`=0
WHERE `QuestID` IN (29787,29788,29789) AND `Idx1`=0 AND `Idx2`=0;
UPDATE `quest_poi_points` SET `X`=422, `Y`=3642, `VerifiedBuild`=0
WHERE `QuestID`=29792 AND `Idx1`=0 AND `Idx2`=0;
UPDATE `quest_poi_points` SET `X`=252, `Y`=3929, `VerifiedBuild`=0
WHERE `QuestID`=30767 AND `Idx1`=0 AND `Idx2`=0;
UPDATE `quest_poi_points` SET `X`=1670, `Y`=-4343, `VerifiedBuild`=0
WHERE `QuestID` IN (31012,31013) AND `Idx1`=0 AND `Idx2`=0;
