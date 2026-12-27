-- Where Kings Walk / Saurfang's Blessing. The quest descriptions have
-- the Legion recipients. The older offer text and quest enders disagree.
DELETE FROM `creature_questender` WHERE (`quest`=13188 AND `id`=29611)
OR (`quest`=13189 AND `id`=86832);
UPDATE `quest_offer_reward` SET `RewardText`=REPLACE(REPLACE(`RewardText`,'Varian','Anduin'),'a stain upon my floor','in irons') WHERE `ID`=13188;
UPDATE `quest_offer_reward` SET `RewardText`=CONCAT(SUBSTRING_INDEX(`RewardText`,'I have ever only known',1),
'Indeed, this is a rare event.$B$BYes. For Tirion Fordring',SUBSTRING_INDEX(`RewardText`,'Yes. For Tirion Fordring',-1))
WHERE `ID`=13189 AND `RewardText` LIKE '%<Thrall%';

-- Use the Saurfang linked to this quest in the original world database.
-- The newer template 100636 refers to a display missing from the 7.3.5 client.
-- Confine Chapter V to the interior so the city and guards stay visible.
DELETE FROM `creature` WHERE `guid`=460003 AND `id`=14720 AND `map`=1;
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`unit_flags`) VALUES
(460003,14720,1,'0',177,1669.58,-4343.08,28.4461,3.61283,120,2,768);
DELETE FROM `phase_area` WHERE `AreaId`=5356 AND `PhaseId`=177;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (5356,177,'Grommash Hold - deliver Tirion Fordring''s letter');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=177 AND `SourceEntry`=5356;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(26,177,5356,28,13189,'Grommash Hold - Saurfang receives the knights of the Ebon Blade');

UPDATE `creature_template` SET `ScriptName`='npc_ebon_blade_reception' WHERE `entry` IN (14720,107574);

-- Separate the fourteen fallen knights from the four defenders at the
-- teleporter. Zero in creature.unit_flags inherits the template's value.
UPDATE `creature` SET `unit_flags2`=2049, `dynamicflags`=32
WHERE `map`=0 AND `id`=31094 AND `guid` BETWEEN 130471 AND 130484;
UPDATE `creature_template` SET `unit_flags`=32768, `unit_flags2`=2048, `dynamicflags`=0, `ScriptName`='npc_acherus_defender' WHERE `entry`=31094;
