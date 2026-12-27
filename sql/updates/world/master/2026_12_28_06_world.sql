-- An End To All Things... Each Frozen Deathbolt effect has a different
-- damage range. Crusaders take the first, ballistas the second.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=53115 AND `SourceGroup` IN (1,2);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,53115,0,31,3,29102,'Frozen Deathbolt - Hearthglen Crusader'),
(13,1,53115,1,31,3,29103,'Frozen Deathbolt - Tirisfal Crusader'),
(13,2,53115,0,31,3,29104,'Frozen Deathbolt - Scarlet Ballista');
