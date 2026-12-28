-- Progress through the six Kezan phases using the player's persistent quest
-- state. Status flags are 1 (none), 2 (complete), 8 (active), 64 (rewarded).
DELETE FROM `phase_area` WHERE `AreaId`=4737 AND `PhaseId` BETWEEN 379 AND 384;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(4737,379,'Kezan - Life of the Party'),(4737,380,'Kezan - Pirate Party Crashers'),
(4737,381,'Kezan - The Uninvited Guest'),(4737,382,'Kezan - A Bazillion Macaroons?!'),
(4737,383,'Kezan - Raising the ransom'),(4737,384,'Kezan - 447 and Life Savings');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` BETWEEN 379 AND 384 AND `SourceEntry`=4737;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(26,379,4737,0,47,14113,8,'Kezan - Entertain guests for Candy'),
(26,379,4737,1,47,14153,8,'Kezan - Entertain guests for Chip'),
(26,380,4737,0,47,14113,66,'Kezan - Candy party finished'),
(26,380,4737,0,47,14115,11,'Kezan - Pirates not turned in'),
(26,380,4737,1,47,14153,66,'Kezan - Chip party finished'),
(26,380,4737,1,47,14115,11,'Kezan - Pirates not turned in'),
(26,381,4737,0,47,14115,64,'Kezan - Pirates defeated'),
(26,381,4737,0,47,14120,1,'Kezan - Before leaving Gallywix'),
(26,382,4737,0,47,14120,10,'Kezan - Meet Sassy outside'),
(26,383,4737,0,47,14120,64,'Kezan - Raise the money'),
(26,383,4737,0,47,14125,1,'Kezan - Before 447'),
(26,384,4737,0,47,14125,74,'Kezan - Destroy HQ and evacuate');

-- Place the Trade Prince at the upstairs quest POI and keep Megs outside for Robbing Hoods.
UPDATE `creature` SET `zoneId`=4737,`areaId`=4765,`PhaseId`=381,`position_x`=-8423,`position_y`=1348,`position_z`=114.848,`orientation`=1.57,`spawndist`=0,`MovementType`=0
 WHERE `guid`=251597 AND `id`=35222 AND `map`=648;
DELETE FROM `creature` WHERE `guid`=460004 AND `id`=34874 AND `map`=648;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 460004,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,383,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`
FROM `creature` WHERE `guid`=252777 AND `id`=34874;

-- Spell areas also restore the action bar after a reconnect or an abandon/reaccept.
DELETE FROM `spell_area` WHERE `area`=4737 AND `quest_start` IN (14113,14153) AND `spell` IN (66908,66927,66928,66985);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`flags`,`quest_start_status`) VALUES
(66908,4737,14113,3,8),(66908,4737,14153,3,8),
(66928,4737,14113,3,8),(66927,4737,14153,3,8),
(66985,4737,14113,3,8),(66985,4737,14153,3,8);

-- The guests already have request auras. Only thank the player on a matching response.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=35186 AND `id`=10 AND `action_type`=1 AND `action_param1`=5;
DELETE FROM `spell_script_names` WHERE `spell_id` BETWEEN 66909 AND 66913 AND `ScriptName`='spell_kezan_party_favor';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(66909,'spell_kezan_party_favor'),(66910,'spell_kezan_party_favor'),(66911,'spell_kezan_party_favor'),
(66912,'spell_kezan_party_favor'),(66913,'spell_kezan_party_favor');
