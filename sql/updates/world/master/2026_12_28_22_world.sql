-- Do it Yourself. Even a lethal hit should make a debtor surrender.
UPDATE `smart_scripts` SET `target_type`=1 WHERE `source_type`=0 AND `entryorguid` IN (34835,34876,34877,34878) AND `event_type`=2 AND `action_type`=33;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (34835,34876,34877,34878) AND `id`=10;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`action_type`,`action_param1`,`target_type`,`comment`)
SELECT `entry`,0,10,25,42,1,1,CONCAT(`name`,' - On reset - Survive at 1 HP') FROM `creature_template` WHERE `entry` IN (34835,34876,34877,34878);

-- Swindle Street. The ten stacks of macaroons are collected on turn-in.
UPDATE `gossip_menu_option` SET `OptionType`=1, `OptionNpcFlag`=1 WHERE `MenuId` IN (10620,10622,10624) AND `OptionIndex`=0;
UPDATE `smart_scripts` SET `event_param1`=CASE `entryorguid` WHEN 35126 THEN 10620 WHEN 35128 THEN 10622 ELSE 10624 END
WHERE `source_type`=0 AND `entryorguid` IN (35126,35128,35130) AND `event_type`=62;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10620,10622,10624) AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`)
SELECT 15,`gossip_menu_id`,0,`ID`-14109,9,`ID`,0,0,'Swindle Street - The New You in progress'
FROM `creature_template` CROSS JOIN `quest_template` WHERE `entry` IN (35126,35128,35130) AND `ID` IN (14109,14110)
UNION ALL
SELECT 15,`gossip_menu_id`,0,`ID`-14109,2,47045+(`entry`-35126) DIV 2,1,1,'Swindle Street - Missing purchase'
FROM `creature_template` CROSS JOIN `quest_template` WHERE `entry` IN (35126,35128,35130) AND `ID` IN (14109,14110)
UNION ALL
SELECT 15,`gossip_menu_id`,0,`ID`-14109,2,47044,10,0,'Swindle Street - Carrying the macaroons'
FROM `creature_template` CROSS JOIN `quest_template` WHERE `entry` IN (35126,35128,35130) AND `ID` IN (14109,14110);

UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID` IN (14070,14109,14110,24503,24520,28414) AND `RewardSpell` IN (66766,91182,91127);
UPDATE `quest_template` SET `ItemDropQuantity4`=0 WHERE `ID`=14070 AND `ItemDrop4`=0;

-- The Buccaneer is a spell-click console. The two vehicles have different
-- action bars. Both versions of Fourth and Goal use the kicking vehicle.
DELETE FROM `creature_queststarter` WHERE `id`=37114 AND `quest`=24502;
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~2 WHERE `entry`=37114;
UPDATE `creature_template` SET `npcflag`=`npcflag` | 16777216 WHERE `entry`=48526;
UPDATE `creature_template` SET `VehicleId`=IF(`entry`=37179,579,582),`ScriptName`='npc_kezan_buccaneer' WHERE `entry` IN (37179,37213);
DELETE FROM `spell_area` WHERE `area`=4737 AND `spell` IN (90161,94568) AND `quest_start` IN (24502,24503,28414);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`flags`,`quest_start_status`) VALUES
(90161,4737,24502,3,8),(90161,4737,24503,3,8),(90161,4737,28414,3,8),
(94568,4737,24503,3,8),(94568,4737,28414,3,8);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=48526 AND `spell_id` IN (70015,70075);
INSERT INTO `npc_spellclick_spells` VALUES (48526,70015,3,0),(48526,70075,3,0);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=18 AND `SourceGroup`=48526 AND `SourceEntry` IN (70015,70075))
 OR (`SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (70015,69993,70052));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(18,48526,70015,0,9,24502,0,'Buccaneer - Necessary Roughness in progress'),
(18,48526,70075,0,9,24503,0,'Buccaneer - Fourth and Goal in progress'),
(18,48526,70075,1,9,28414,0,'Buccaneer - Fourth and Goal from Coach Crosscheck'),
(13,1,70015,0,31,3,48526,'Summon the Buccaneer at the starting line'),
(13,1,69993,0,31,3,37114,'Throw Footbomb - Steamwheedle Sharks'),
(13,1,70052,0,31,3,37203,'Kick Footbomb - Goal between the smokestacks');
