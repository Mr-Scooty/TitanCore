-- Both spell vehicles and ground effects use the invisible trigger model.
-- Their first display (1126) is the elemental used to show triggers to GMs.
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (60286,66640);

-- Rappelling Rope Aura links the passenger to the closest anchor on the gun deck.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=130970 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,130970,31,3,40789,'Jade Forest - Rappelling Rope - deck anchor');
