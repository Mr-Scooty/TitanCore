-- Jade Forest - Wars on Two Fronts and the Jade Forest warboards

-- Reaching level 80 starts the faction's Special Duty Assignment. Each item opens its own choice.
DELETE FROM `quest_template_addon` WHERE `ID` IN (49846,49864);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(49846,0,0,0,1),
(49864,0,0,0,1);

-- The other choice reports to the existing Earthen Ring representatives
DELETE FROM `creature_questender` WHERE (`id`,`quest`) IN ((45226,49865));
INSERT INTO `creature_questender` (`id`,`quest`) VALUES
(45226,49865);
DELETE FROM `creature_questender` WHERE (`id`,`quest`) IN ((45244,49851));
INSERT INTO `creature_questender` (`id`,`quest`) VALUES
(45244,49851);

-- Use the faction artwork and the choice IDs on the assignment items
DELETE FROM `playerchoice` WHERE `ChoiceId` IN (354,356);
INSERT INTO `playerchoice` (`ChoiceId`,`UiTextureKitId`,`Question`,`HideWarboardHeader`) VALUES
(354,262,'Special Duty Assignments',0),
(356,261,'Special Duty Assignments',0);

-- Response IDs identify the destination quests on the two reward spells
DELETE FROM `playerchoice_response` WHERE `ChoiceId` IN (354,356);
INSERT INTO `playerchoice_response` (`ChoiceId`,`ResponseId`,`Index`,`ChoiceArtFileId`,`Header`,`Answer`,`Description`,`Confirmation`) VALUES
(354,49851,0,1827763,'Cataclysm!','Respond to the Cataclysm','Deathwing has shattered Azeroth. Join the fight against his forces and defend our world.',''),
(354,49852,1,1827764,'Pandaria!','Fly to Pandaria','A new continent has emerged from the mists of the southern seas. Lead the Horde expedition to Pandaria!',''),
(356,49865,0,1827763,'Cataclysm!','Respond to the Cataclysm','Deathwing has shattered Azeroth. Join the fight against his forces and defend our world.',''),
(356,49866,1,1827764,'Pandaria!','Fly to Pandaria','A new continent has emerged from the mists of the southern seas. Lead the Alliance expedition to Pandaria!','');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((259058,'spell_pandaria_assignment'),(259080,'spell_pandaria_assignment'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(259058,'spell_pandaria_assignment'),
(259080,'spell_pandaria_assignment');

-- The warboards offer their own Jade Forest summons. The Adventure Guide uses the original city quests.
DELETE FROM `gameobject_queststarter` WHERE `id` IN (206111,206294,207321,207322) AND `quest`=29547;
DELETE FROM `gameobject_queststarter` WHERE (`id`,`quest`) IN ((206111,49556),(206111,49864),(206294,49556),(206294,49864),(207321,49556),(207321,49864),(207322,49556),(207322,49864));
INSERT INTO `gameobject_queststarter` (`id`,`quest`) VALUES
(206111,49556),
(206111,49864),
(206294,49556),
(206294,49864),
(207321,49556),
(207321,49864),
(207322,49556),
(207322,49864);
DELETE FROM `gameobject_queststarter` WHERE `id` IN (206109,206116,207323,207325) AND `quest`=29611;
DELETE FROM `gameobject_queststarter` WHERE (`id`,`quest`) IN ((206109,49538),(206109,49846),(206116,49538),(206116,49846),(207323,49538),(207323,49846),(207325,49538),(207325,49846));
INSERT INTO `gameobject_queststarter` (`id`,`quest`) VALUES
(206109,49538),
(206109,49846),
(206116,49538),
(206116,49846),
(207323,49538),
(207323,49846),
(207325,49538),
(207325,49846);

-- Use a cosmetic phase for Nazgrim so players keep seeing Orgrimmar and its command boards
UPDATE `phase_area` SET `PhaseId`=968 WHERE `AreaId`=1637 AND `PhaseId`=815;
UPDATE `conditions` SET `SourceGroup`=968 WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=815 AND `SourceEntry`=1637;
UPDATE `creature` SET `PhaseId`=968 WHERE `guid`=465001 AND `id`=54870 AND `PhaseId`=815;

-- Visibility and terrain
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry` IN (49538,49556,49846,49864);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(19,0,49556,0,47,49864,10,1,'Jade Forest - finish or abandon the Special Duty Assignment before selecting a warboard quest'),
(19,0,49864,0,47,29547,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49864,0,47,49556,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49864,0,47,49866,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49864,0,47,49865,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49538,0,47,49846,10,1,'Jade Forest - finish or abandon the Special Duty Assignment before selecting a warboard quest'),
(19,0,49846,0,47,29611,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49846,0,47,29612,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49846,0,47,49538,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49846,0,47,49852,74,1,'Wars on Two Fronts - offer before a destination has been chosen'),
(19,0,49846,0,47,49851,74,1,'Wars on Two Fronts - offer before a destination has been chosen');
