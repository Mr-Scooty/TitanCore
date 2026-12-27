-- A Special Surprise. The worgen and goblin have valid Legion quests and
-- objectives, but no prisoners in the TDB snapshot. Use the same kneeling
-- pose and phase as the other prisoners in the chapel.
DELETE ca FROM `creature_addon` ca INNER JOIN `creature` c USING (`guid`)
WHERE c.`map`=609 AND c.`id` IN (49355,49356) AND c.`guid` IN (460001,460002);
DELETE FROM `creature` WHERE `map`=609 AND `id` IN (49355,49356) AND `guid` IN (460001,460002);
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`) VALUES
(460001,49355,609,'0',171,1330.9,-5770.8,137.85,2.48,30,10),
(460002,49356,609,'0',171,1325.0,-5741.1,137.60,4.71,30,10);
INSERT INTO `creature_addon` (`guid`,`bytes1`,`bytes2`) VALUES (460001,65544,1),(460002,65544,1);
UPDATE `creature_template` SET `ScriptName`='npc_a_special_surprise' WHERE `entry` IN (49355,49356);

-- Legion broadcast text IDs. Keep the same final prompt and emote group
-- numbers as the other ten prisoners. Restore Lady Eonys's missing line.
DELETE FROM `creature_text` WHERE (`CreatureID` IN (49355,49356) AND `GroupID` IN (0,1,2,3,4,5,6,7,52,53))
OR (`CreatureID`=29074 AND `GroupID`=54);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Type`,`Probability`,`BroadcastTextId`,`comment`) VALUES
(29074,54,0,12,100,29373,'Lady Eonys - recognition'),
(49355,0,0,12,100,49368,'Lord Harford - start'),
(49355,1,0,12,100,49369,'Lord Harford - stand'),
(49355,2,0,12,100,49370,'Lord Harford - name'),
(49355,3,0,12,100,49371,'Lord Harford - recognition'),
(49355,4,0,12,100,49372,'Lord Harford - memories'),
(49355,5,0,12,100,49374,'Lord Harford - think'),
(49355,6,0,12,100,49375,'Lord Harford - listen'),
(49355,7,0,12,100,49376,'Lord Harford - time'),
(49355,52,0,12,100,49377,'Lord Harford - waiting'),
(49355,53,0,16,100,49378,'Lord Harford - dies'),
(49356,0,0,12,100,49380,'Gally Lumpstain - start'),
(49356,1,0,12,100,49381,'Gally Lumpstain - stand'),
(49356,2,0,12,100,49382,'Gally Lumpstain - name'),
(49356,3,0,12,100,49383,'Gally Lumpstain - recognition'),
(49356,4,0,12,100,49384,'Gally Lumpstain - memories'),
(49356,5,0,12,100,49385,'Gally Lumpstain - think'),
(49356,6,0,12,100,49386,'Gally Lumpstain - listen'),
(49356,7,0,12,100,49387,'Gally Lumpstain - time'),
(49356,52,0,12,100,49388,'Gally Lumpstain - waiting'),
(49356,53,0,16,100,49389,'Gally Lumpstain - dies');
