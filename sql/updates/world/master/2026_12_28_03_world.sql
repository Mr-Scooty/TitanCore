-- New Avalon and the Crypt of Remembrance.
DELETE FROM `gameobject` WHERE `map`=609 AND `id`=190936 AND `guid`=66611;
UPDATE `gameobject` SET `PhaseId`=171 WHERE `map`=609 AND `id` IN (190936,190937,190938,190947,191084)
AND `PhaseId`=0 AND `PhaseGroup`=0;

-- How To Win Friends And Influence Enemies. Both Legion weapons proc
-- Persuasive Strike. Only Frost has Dual Wield at the time of opening.
DELETE FROM `item_loot_template` WHERE `Entry`=39418 AND `Item` IN (39371,142274);
INSERT INTO `item_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`MinCount`,`MaxCount`,`Comment`) VALUES
(39418,39371,100,1,2,2,'Ornately Jeweled Box - two one-handed Persuaders'),
(39418,142274,100,1,1,1,'Ornately Jeweled Box - two-handed Persuader');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=5 AND `SourceGroup`=39418 AND `SourceEntry` IN (39371,142274);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(5,39418,39371,25,674,0,'One-handed Persuaders - knows Dual Wield'),
(5,39418,142274,25,674,1,'Two-handed Persuader - does not know Dual Wield');

-- These entry checks used to test the wielder. For a spell cast the
-- implicit source is the player and condition target 1 is the victim.
UPDATE `conditions` SET `ConditionTarget`=1 WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=52781
AND `ConditionTypeOrReference`=31 AND `ConditionValue1`=3 AND `ConditionValue2` IN (28610,28939,28940);
