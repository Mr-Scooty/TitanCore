-- Acherus, Death's Breach, the crypt and the tavern each lead to later
-- chapters. RewardNextQuest alone does not enforce a prerequisite.
UPDATE `quest_template_addon` SET `PrevQuestID`=12670 WHERE `ID`=12680;
UPDATE `quest_template_addon` SET `PrevQuestID`=12714 WHERE `ID`=12716;
UPDATE `quest_template_addon` SET `PrevQuestID`=12720 WHERE `ID`=12723;
UPDATE `quest_template_addon` SET `PrevQuestID`=12723 WHERE `ID`=12725;
UPDATE `quest_template_addon` SET `PrevQuestID`=12738 WHERE `ID` IN
(12739,12742,12743,12744,12745,12746,12747,12748,12749,12750,28649,28650);
UPDATE `quest_template_addon` SET `PrevQuestID`=12751 WHERE `ID`=12754;
UPDATE `quest_template_addon` SET `PrevQuestID`=12757 WHERE `ID`=12778;
UPDATE `quest_template_addon` SET `PrevQuestID`=12800 WHERE `ID`=12801;

-- All four branches in Havenshire must be finished. Keep the existing
-- negative group and include the farmer/soldier and deathcharger quests.
UPDATE `quest_template_addon` SET `NextQuestID`=12697, `ExclusiveGroup`=-12733
WHERE `ID` IN (12678,12679,12687,12733);

-- Separate conditions keep Noth's Special Brew available as soon as the
-- Plaguebringer's Request is complete, even with the other jobs outstanding.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0
AND `ConditionTypeOrReference`=8 AND `ElseGroup`=0 AND
((`SourceEntry`=12723 AND `ConditionValue1` IN (12716,12722)) OR (`SourceEntry`=12754 AND `ConditionValue1`=12724));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,12723,8,12716,'Behind Scarlet Lines requires The Plaguebringer\'s Request'),
(19,12723,8,12722,'Behind Scarlet Lines requires Lambs To The Slaughter'),
(19,12754,8,12724,'Ambush At The Overlook requires The Path Of The Righteous Crusader');

-- Use the speaker in the active chapter.
DELETE FROM `creature_queststarter` WHERE (`quest`=12697 AND `id` IN (28377,28658))
OR (`quest`=12779 AND `id` IN (25462,29110));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (28377,12697),(29110,12779);
