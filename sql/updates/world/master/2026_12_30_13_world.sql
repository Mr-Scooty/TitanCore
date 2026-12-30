-- The two pre-launch chapters are available as recollections in the
-- Violet Citadel. Do not replace the normal 7.3.5 hand-off to quest 44663.
UPDATE `creature_template` SET `minlevel`=110,`maxlevel`=110,`faction`=35,`npcflag`=1,`unit_flags`=33536,`unit_flags2`=2048,`gossip_menu_id`=20489 WHERE `entry`=113873;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=20489 AND `OptionIndex`=2;
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextID`,`OptionType`,`OptionNpcFlag`) VALUES
(20489,2,0,'I want to experience the Siege of Dalaran and summoning of Alodi.',123229,1,1);
DELETE FROM `creature` WHERE `guid` BETWEEN 461580 AND 461580 AND `map`=1220;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461580,113873,1220,7502,7502,'0',0,-864.109,4624.17,749.641,6.20359,120,0,'');
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_archivist_elysiana' WHERE `entry` IN (113873);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((180599,'spell_elysiana_revisit_chapter'), (180679,'spell_elysiana_revisit_chapter'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(180599,'spell_elysiana_revisit_chapter'),
(180679,'spell_elysiana_revisit_chapter');

-- Return to Stormwind from the Greyfang Enclave. Spell 121857 and its
-- destination in the Wizard's Sanctum are already in the world database.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 303750 AND 303750 AND `map`=1220;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(303750,246002,1220,7502,7508,'0',0,-930.149,4547.72,729.23,0.89742,0.43381,0.90101,30,255,1);

-- The start spells mark the chapter being recalled. The last quests
-- already carry the return spells (215606 and 229730).
DELETE FROM `quest_template_addon` WHERE `ID` IN (40717,40755,44182,44421,44500);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`SourceSpellID`,`ProvidedItemCount`) VALUES
(40717,0,232603,0),
(40755,42970,0,0),
(44182,40755,232604,0),
(44421,44182,0,1),
(44500,44421,0,0);

-- Both faction versions of Calling of the Council lead to The Diamond King.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=42970;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,42970,0,8,40717,'The Diamond King - Calling of the Council (Alliance)'),
(19,42970,1,8,40718,'The Diamond King - Calling of the Council (Horde)');
