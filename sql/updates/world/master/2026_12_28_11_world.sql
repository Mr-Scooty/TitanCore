-- The two Orgrimmar arrivals load these patrols in the Valley of Strength.
-- Krixx spawns on the first node of the unassigned loop in waypoint_data.
INSERT INTO `creature_addon` (`guid`, `path_id`, `bytes2`)
SELECT c.`guid`, w.`id`, a.`bytes2` FROM `creature` c
JOIN `creature_template_addon` a ON a.`entry`=c.`id`
JOIN `waypoint_data` w ON w.`id`=120 AND w.`point`=1
WHERE c.`map`=1 AND c.`id`=23635 AND c.`guid`=3466
AND ABS(c.`position_x`-w.`position_x`)<0.1 AND ABS(c.`position_y`-w.`position_y`)<0.1
AND NOT EXISTS (SELECT 1 FROM `creature_addon` WHERE `guid`=3466);

-- Only the formation leader follows path 2871370. Match the other patrols
-- and let the two wingmen follow their offsets in creature_formations.
UPDATE `creature` c JOIN `creature_formations` f ON f.`memberGUID`=c.`guid`
SET c.`MovementType`=0 WHERE c.`map`=1 AND c.`id`=51346 AND f.`leaderGUID`=287137
AND c.`guid` IN (287136,287138) AND c.`MovementType`=2;
