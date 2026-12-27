-- The 7.3.5 client supplies one Scourgestone in every Death Knight outfit.
-- Its map binding removes it on leaving the Scarlet Enclave.
DELETE FROM `playercreateinfo_item` WHERE `race`=0 AND `class`=6 AND `itemid`=40582 AND `amount`=-1;

-- The Light of Dawn changes the player's bind to the liberated Ebon Hold.
-- Use Death Gate to get there even while still on the starting map.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=54403
AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=12801;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(17,54403,8,12801,1,'Scourgestone - only while serving the Lich King');
