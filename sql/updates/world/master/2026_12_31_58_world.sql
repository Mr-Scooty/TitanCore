-- Jade Forest - both Lorewalker Cho entries offer Potency, Body and Hue.
-- Keep the guide beside the birds for turn-in and the follow-ups. Players
-- who leave after feeding the birds can also finish at the map marker.
UPDATE `spell_area` SET `flags`=1,`quest_start_status`=8 WHERE `spell`=123331 AND `area`=5940 AND `quest_start`=31130;
UPDATE `conditions` SET `ConditionTypeOrReference`=47,`ConditionValue2`=66
WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=922 AND `SourceEntry`=5785 AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=31130;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=922 AND `SourceEntry`=5785 AND `ConditionTypeOrReference`=1 AND `ConditionValue1`=123331;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,922,5785,1,123331,1,1,'Dreamer''s Pavilion - show Cho at the table after leaving the personal guide');
