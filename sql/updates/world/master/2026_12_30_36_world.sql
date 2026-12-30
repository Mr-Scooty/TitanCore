-- Keep the harbor weather between turning in The Legion Returns and
-- accepting To Be Prepared, including the time spent deciding about Lee's
-- skip. A character who took the shortcut can still have 40519 rewarded.
UPDATE `spell_area` SET `quest_start_status`=74,`quest_end`=42782,`quest_end_status`=1
WHERE `spell`=214608 AND `area`=4411 AND `quest_start`=40519 AND `quest_end`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=214608
AND `SourceGroup`=0 AND `ElseGroup`=0 AND `ConditionValue1` IN (44659,44663,43806);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(17,214608,8,44659,0,1,'Stormwind Harbor - stand down after the shortcut'),
(17,214608,47,44663,74,1,'Stormwind Harbor - stand down once Dalaran is ready'),
(17,214608,47,43806,66,1,'Stormwind Harbor - stand down after the boosted assault');
