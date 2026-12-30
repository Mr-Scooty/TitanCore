-- The northern pier belongs to the third fleet while phase 6821 is active.
-- Keep the Northrend ship running for other players, including its crew.
-- 128 excludes the listed phase from a default spawn even alongside phase 169.
UPDATE `transports` SET `phaseUseFlags`=128,`phaseId`=6821
WHERE `entry`=190536 AND `phaseUseFlags`=0 AND `phaseId` IN (0,169) AND `phaseGroup`=0;

UPDATE `creature` SET `phaseUseFlags`=128,`phaseId`=6821
WHERE `phaseUseFlags`=0 AND `phaseId` IN (0,169) AND `phaseGroup`=0 AND (
    (`map`=614 AND `id` IN (31788,31789,31790,31791,31792,31793)) OR
    (`map`=0 AND (`guid`,`id`) IN ((313520,29712),(313523,26548),(313526,29712)))
);

-- ScreenEffect 1253 is the Stormwind Harbor pre-launch sky, with weather 81.
-- Limit it to the dock area and use the same quest states for boosted players.
DELETE FROM `spell_area` WHERE `spell`=214608 AND `area`=4411;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`) VALUES
(214608,4411,40519,10,0,11),
(214608,4411,42782,74,42740,9),
(214608,4411,43806,8,0,11);
