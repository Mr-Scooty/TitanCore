-- The Final Blow! - Kor'kron Dubs at the top of the ramp, Doren's escape
-- and the survivors on the roof after Taran Zhu's intervention.
-- Hide the static actors while the individual player watches the corresponding
-- client scene. Rell at Garrosh'ar Point uses the same mechanism.
UPDATE `conditions` SET `ScriptName`='condition_jade_beachhead'
WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (827,833,834) AND `SourceEntry`=5785 AND `ConditionTypeOrReference`=6;

DELETE FROM `phase_area` WHERE `AreaId`=5785 AND `PhaseId`=974;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,974,'Thunder Hold - Taran Zhu and the Kor''kron after the sha leaves Nazgrim');

-- Match Nazgrim's follow-up quests but exclude the pre-turn-in objective group.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=974 AND `SourceEntry`=5785;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`ScriptName`,`Comment`)
SELECT 26,974,5785,`ElseGroup`-1,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,
    IF(`ConditionTypeOrReference`=6,'condition_jade_beachhead',''),'Thunder Hold - Taran Zhu and the Kor''kron after the sha leaves Nazgrim'
FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=834 AND `SourceEntry`=5785 AND `ElseGroup` IN (1,2,3);
UPDATE `creature` SET `PhaseId`=974 WHERE `guid`=465461 AND `id`=66657;

DELETE FROM `creature` WHERE `guid` BETWEEN 468100 AND 468106;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`ScriptName`) VALUES
(468100,64868,870,833,972,1,3152.01,-958.40,324.779,5.09162,60,'npc_jade_dubs'),
(468101,66915,870,974,972,1,3161.82,-908.56,324.779,1.86978,60,''),
(468102,66915,870,974,972,1,3165.97,-912.76,324.779,1.29458,60,''),
(468103,66915,870,974,972,1,3168.47,-908.13,324.779,1.97581,60,''),
(468104,66915,870,974,972,1,3154.54,-909.12,324.779,1.03649,60,''),
(468105,66915,870,974,972,1,3150.29,-914.20,324.779,1.40396,60,''),
(468106,66915,870,974,972,1,3146.28,-907.74,324.779,0.771236,60,'');

-- These actors stand guard. The scene's knockdown does not persist on the survivors.
UPDATE `creature_template` SET `unit_flags`=33536,`unit_flags2`=`unit_flags2` & ~1 WHERE `entry` IN (64868,66915);

-- Defenders call out the player trying to reach Doren. Broadcast text holds
-- both the class / gender substitutions and the localized audio.
DELETE FROM `creature_text` WHERE `CreatureID` IN (66285,66288) AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Type`,`Probability`,`BroadcastTextId`,`comment`) VALUES
(66285,0,0,14,100,68327,'Thunder Hold Infantryman - Hold the line'),
(66288,0,0,14,100,68329,'Thunder Hold Sharp-Shooter - Incoming');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND (`entryorguid`,`id`) IN ((66285,1),(66288,3));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_flags`,`action_type`,`target_type`,`comment`) VALUES
(66285,0,1,4,100,1,1,7,'Thunder Hold Infantryman - On aggro during The Final Blow! - Yell'),
(66288,0,3,4,100,1,1,7,'Thunder Hold Sharp-Shooter - On aggro during The Final Blow! - Yell');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND (`SourceEntry`,`SourceGroup`) IN ((66285,2),(66288,4)) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(22,2,66285,9,31769,'Thunder Hold Infantryman - The Final Blow! in progress'),
(22,4,66288,9,31769,'Thunder Hold Sharp-Shooter - The Final Blow! in progress');
