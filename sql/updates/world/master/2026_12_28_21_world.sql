-- Kezan. Both mine jobs follow Taking Care of Business and lead to Kaja'Cola.
UPDATE `quest_template_addon` SET `NextQuestID`=0 WHERE `ID`=14138 AND `NextQuestID`=14069;
UPDATE `quest_template_addon` SET `PrevQuestID`=14138, `ExclusiveGroup`=-14069, `NextQuestID`=25473 WHERE `ID` IN (14069,14075);

-- Only Megs offers Rolling with my Homies. The riders are credit targets.
DELETE FROM `creature_queststarter` WHERE `quest`=14071 AND `id` IN (34957,34958,34959);
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~2 WHERE `entry` IN (34957,34958,34959);
UPDATE `creature_template` SET `VehicleId`=448, `ScriptName`='npc_kezan_hot_rod' WHERE `entry`=34840;
UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID`=14071 AND `RewardSpell`=66607;

-- Each waiting friend uses a different quest invisibility type.
DELETE FROM `spell_area` WHERE `area`=4737 AND `quest_start`=14071 AND `spell` IN (49416,49417,60922);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`flags`,`quest_start_status`) VALUES
(49416,4737,14071,3,8),(49417,4737,14071,3,8),(60922,4737,14071,3,8);

-- Keep the keys for driving around Kezan after the first trip.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=66393 AND `SourceGroup`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(17,66393,4,4737,0,'Keys to the Hot Rod - Kezan only'),
(17,66393,47,14071,74,'Keys to the Hot Rod - Rolling with my Homies taken or rewarded'),
(17,66393,47,14126,1,'Keys to the Hot Rod - Before Life Savings');

-- Candy and Chip offer their errands only after the pickups. Their party
-- invitations require the outfit, the debt collection and the football win.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` IN (26711,26712,14113,14153);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,26712,20,0,'Candy Cane - Male character'),
(19,26711,20,1,'Chip Endale - Female character'),
(19,26712,8,14071,'Candy Cane - Rolling with my Homies rewarded'),
(19,26711,8,14071,'Chip Endale - Rolling with my Homies rewarded'),
(19,14113,8,14109,'Candy Cane - The New You rewarded'),
(19,14153,8,14110,'Chip Endale - The New You rewarded'),
(19,14113,8,14070,'Candy Cane - Do it Yourself rewarded'),
(19,14153,8,14070,'Chip Endale - Do it Yourself rewarded'),
(19,14113,8,24520,'Candy Cane - Give Sassy the News rewarded'),
(19,14153,8,24520,'Chip Endale - Give Sassy the News rewarded');

DELETE FROM `spell_script_names` WHERE `spell_id`=66393 AND `ScriptName`='spell_kezan_hot_rod';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (66393,'spell_kezan_hot_rod');

-- Retired class tutorials and the empty key tracking record are not quests to offer.
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN
((34673,14007),(34689,14008),(34692,14009),(34693,14010),(34695,14011),(34696,14012),(34697,14013),(34874,28607));
