-- The first contact after Life Savings is an auto-complete quest. The original
-- data has the turn-in text and ender, but no visible Doc at the wreck.
DELETE FROM `creature` WHERE `guid`=460005 AND `id`=36608 AND `map`=648;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (460005,36608,648,4720,4721,'0',170,536.3,3272.3,0.25,2.75,120);
DELETE FROM `creature_addon` WHERE `guid`=460005;
INSERT INTO `creature_addon` (`guid`,`auras`) VALUES (460005,'49414');
DELETE FROM `spell_area` WHERE `area`=4721 AND `spell`=49416 AND `quest_start`=14126;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`flags`,`quest_start_status`,`quest_end_status`)
VALUES (49416,4721,14126,14239,3,64,11);
DELETE FROM `creature_queststarter` WHERE `id`=36608 AND `quest`=14239;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (36608,14239);

-- Characters who completed Kezan see Doc first. Preserve existing access for
-- characters who arrived on the Lost Isles without completing Life Savings.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` IN (14239,14001,14474)
AND `ConditionTypeOrReference`=8 AND `ConditionValue1` IN (14126,14239);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(19,14239,0,8,14126,0,'Doc Zapnozzle - After Life Savings'),
(19,14001,0,8,14239,0,'Geargrinder Gizmo - After Doc Zapnozzle'),
(19,14474,0,8,14239,0,'Geargrinder Gizmo - After Doc Zapnozzle'),
(19,14001,1,8,14126,1,'Geargrinder Gizmo - No Kezan transfer'),
(19,14474,1,8,14126,1,'Geargrinder Gizmo - No Kezan transfer');

-- Vinny's souvenir stand has inventory, but its only menu row had no vendor action.
UPDATE `gossip_menu_option` SET `OptionType`=3, `OptionNpcFlag`=128 WHERE `MenuId`=10903 AND `OptionIndex`=0;

-- Use the client's item creation spells in place of raw inventory grants.
UPDATE `smart_scripts` SET `action_type`=85, `action_param1`=CASE `entryorguid` WHEN 35126 THEN 66780 WHEN 35128 THEN 66781 ELSE 66782 END,
 `action_param2`=2, `comment`='Swindle Street - On gossip selection - Create purchase for the shopper'
WHERE `source_type`=0 AND `entryorguid` IN (35126,35128,35130) AND `id`=0 AND `event_type`=62;

-- Both versions of Life of the Party remove the ensemble, including Chip's route.
UPDATE `smart_scripts` SET `action_param1`=66908, `comment`='Sassy Hardwrench - On Life of the Party rewarded - Remove party ensemble'
WHERE `source_type`=0 AND `entryorguid`=34668 AND `id`=10 AND `event_param1`=14153 AND `action_type`=28;
