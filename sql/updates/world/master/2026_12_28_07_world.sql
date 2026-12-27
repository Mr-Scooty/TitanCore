-- The Light of Dawn. Keep Holy Wrath's direct hit on its victim, but
-- chain the exponentially increasing hits through the Scourge army.
-- A late jump was doing more than twice a buffed knight's maximum health.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=53638 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(13,1,53638,31,3,'Defender of the Light - Holy Wrath - chain to creatures');
