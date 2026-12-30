-- To Be Prepared. Only the Light-Infused Crystals' enchantment is restricted
-- to demons. Other versions of Holy Enchantment also trigger Holy Smite.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=24 AND `SourceEntry`=215598 AND `ConditionTypeOrReference`=24 AND `ConditionTarget`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`Comment`) VALUES
(24,215598,24,1,3,'Holy Enchantment from Light-Infused Crystals can only smite demons');
