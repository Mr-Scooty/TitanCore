-- Pandaren arrival and the two city walks. The acceptance spells are
-- also used when the player logs in with either quest still in the log.
UPDATE `quest_template_addon` SET `SourceSpellID`=120344 WHERE `ID`=30987;
UPDATE `quest_template_addon` SET `SourceSpellID`=120749 WHERE `ID`=31012;
UPDATE `quest_template_addon` SET `ScriptName`='q_wandering_isle_departure' WHERE `ID` IN (31450,30987,31012,31013);
DELETE FROM `smart_scripts` WHERE `entryorguid`=60570 AND `source_type`=0 AND `id` IN (0,1,2);
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=60570 AND `AIName`='SmartAI';

-- In Legion the audience is with Anduin. The 7.3.5 client has no
-- definition for 225999. The quest script dismisses Aysa and Jojo.
DELETE FROM `creature_questender` WHERE `quest`=30987 AND `id`=29611;
UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID`=30987 AND `RewardSpell`=225999;
DELETE FROM `creature` WHERE `guid`=452115 AND `id`=60567 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(452115, 60567, 0, '0', 1162, -9126.3, 391.1, 91.2, 3.3, 120);
UPDATE `creature_template` SET `unit_flags`=33536 WHERE `entry` IN (60565,60566,60567,61792,61793);
UPDATE `creature_template` SET `ScriptName`='npc_tushui_companion' WHERE `entry` IN (61792,61793);
