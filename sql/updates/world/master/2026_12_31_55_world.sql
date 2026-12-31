-- Jade Forest - Paw'don Village and Strongarm Airstrip services

-- Village supplies
DELETE FROM `npc_vendor` WHERE `ExtendedCost`=0 AND `type`=1 AND (`entry`,`item`) IN ((55180,74636),(55180,81405),(55180,81406),(55180,81413),(55180,81414),(64596,81407),(64596,81415),(66219,2504),(66219,2505),(66219,2506),(66219,2507),(66219,3026),(66219,3027),(66219,15807),(66219,15808),(66219,15809),(66223,3371),(66223,6532),(66223,14341),(66223,20815),(66223,38426),(66223,39354),(66223,39505),(66230,37460),(66236,74636),(66236,81400),(66236,81401),(66236,81402),(66236,81403),(66236,81404),(66236,81405),(66236,81406),(66236,81408),(66236,81409),(66236,81410),(66236,81411),(66236,81412),(66236,81413),(66236,81414),(66236,82451),(66238,159),(66238,4470),(66238,58274),(66238,60335),(66238,81400));
INSERT INTO `npc_vendor` (`entry`,`item`) VALUES
(55180,74636),
(55180,81405),
(55180,81406),
(55180,81413),
(55180,81414),
(64596,81407),
(64596,81415),
(66219,2504),
(66219,2505),
(66219,2506),
(66219,2507),
(66219,3026),
(66219,3027),
(66219,15807),
(66219,15808),
(66219,15809),
(66223,3371),
(66223,6532),
(66223,14341),
(66223,20815),
(66223,38426),
(66223,39354),
(66223,39505),
(66230,37460),
(66236,74636),
(66236,81400),
(66236,81401),
(66236,81402),
(66236,81403),
(66236,81404),
(66236,81405),
(66236,81406),
(66236,81408),
(66236,81409),
(66236,81410),
(66236,81411),
(66236,81412),
(66236,81413),
(66236,81414),
(66236,82451),
(66238,159),
(66238,4470),
(66238,58274),
(66238,60335),
(66238,81400);

-- Mishka (First Aid), Kiryn (Skinning), Gorrok (Mining) and Shokia (Herbalism).
-- Map both direct trainer requests and the Train me option on quest givers.
DELETE FROM `creature_default_trainer` WHERE `CreatureId` IN (54614,56227,55180,55522,55523);
INSERT INTO `creature_default_trainer` (`CreatureId`,`TrainerId`) VALUES
(54614,160),
(56227,160),
(55180,196),
(55522,91),
(55523,133);
DELETE FROM `gossip_menu_option_trainer` WHERE `MenuId` IN (53080,53081,53082,53083);
DELETE FROM `gossip_menu_option` WHERE `MenuId` IN (53080,53081,53082,53083);
DELETE FROM `gossip_menu` WHERE `MenuId` IN (53080,53081,53082,53083);
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53080,68),
(53081,68),
(53082,68),
(53083,68);
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`)
SELECT m.`MenuId`, o.`OptionIndex`, o.`OptionIcon`, o.`OptionText`, o.`OptionBroadcastTextId`, o.`OptionType`, o.`OptionNpcFlag`
FROM `gossip_menu` m JOIN `gossip_menu_option` o ON o.`MenuId`=0
WHERE m.`MenuId` IN (53080,53081,53082,53083) AND (o.`OptionIndex`=3 OR (m.`MenuId`=53081 AND o.`OptionIndex` IN (1,6)));
INSERT INTO `gossip_menu_option_trainer` (`MenuId`,`OptionIndex`,`TrainerId`) VALUES
(53080,3,160),
(53081,3,196),
(53082,3,91),
(53083,3,133);
UPDATE `creature_template` SET `gossip_menu_id`=53080 WHERE `entry`=54614;
UPDATE `creature_template` SET `gossip_menu_id`=53080 WHERE `entry`=56227;
UPDATE `creature_template` SET `gossip_menu_id`=53081 WHERE `entry`=55180;
UPDATE `creature_template` SET `gossip_menu_id`=53082 WHERE `entry`=55522;
UPDATE `creature_template` SET `gossip_menu_id`=53083 WHERE `entry`=55523;
