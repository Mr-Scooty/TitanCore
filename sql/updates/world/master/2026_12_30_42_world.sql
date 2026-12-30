-- The Fallen Lion. The area dummy on the handover has no target entry
-- in SpellEffect. Deliver the letter only to Anduin, even in a crowded room.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=197794;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,2,197794,31,3,100429,'The Fallen Lion - deliver the letter to Anduin Wrynn');

-- Use the same non-PvP court faction as Anduin after the audience (100973).
UPDATE `creature_template` SET `faction`=1812 WHERE `entry`=100429;
