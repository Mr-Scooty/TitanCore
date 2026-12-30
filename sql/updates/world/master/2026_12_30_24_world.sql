-- The third chapter of the archive. Keep the optional Stormwind portal
-- objective and use the original summons to the Chamber of the Guardian.
UPDATE `quest_template_addon` SET `ScriptName`='q_dalaran_under_siege' WHERE `ID`=44182;
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN ((113986,44421),(113986,44500));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(113986,44421),
(113986,44500);

-- ConversationLine supplies the localized text, audio and animation for each line.
DELETE FROM `conversation_actor_template` WHERE `Id` IN (113986);
INSERT INTO `conversation_actor_template` (`Id`,`CreatureId`,`CreatureModelId`) VALUES
(113986,113986,65834);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (3827);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`Idx`) VALUES
(3827,113986,0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (8609,8610);
INSERT INTO `conversation_line_template` (`Id`,`StartTime`,`ActorIdx`) VALUES
(8609,0,0),
(8610,6094,0);
DELETE FROM `conversation_template` WHERE `Id` IN (3827);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`LastLineEndTime`,`ScriptName`) VALUES
(3827,8609,16440,'');
-- The two sizes of arcane energy use different creature displays.
-- Keep the small orbs from build 25549, including the ones above
-- Krasus' Landing. They are not targets of the crystal.
UPDATE `creature_template` SET `minlevel`=1,`maxlevel`=1,`faction`=7,`unit_flags`=33536,`unit_flags2`=2048,`InhabitType`=4,`speed_run`=0.992063 WHERE `entry`=113917;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=7,`unit_flags`=33536,`unit_flags2`=2048,`InhabitType`=4 WHERE `entry`=113919;
DELETE FROM `creature_template_addon` WHERE `entry` IN (113917,113919);
INSERT INTO `creature_template_addon` (`entry`,`bytes1`,`bytes2`) VALUES (113917,50331648,1),(113919,50331648,1);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (113919);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(113919,98,110);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((227039,'spell_neutralize_anomalous_energies'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(227039,'spell_neutralize_anomalous_energies');
DELETE FROM `creature` WHERE `guid` BETWEEN 461617 AND 461634 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461617,113917,0,41,7881,'0',5829,-11284.06,-1966.086,759.8243,1.38447,120,0,''),
(461618,113917,0,41,7881,'0',5829,-11208.76,-2017.472,755.7108,2.08292,120,0,''),
(461619,113917,0,41,7881,'0',5829,-11192.42,-2085.805,780.4106,5.38774,120,0,''),
(461620,113917,0,41,7881,'0',5829,-11183.5,-2026.873,761.0729,3.69377,120,0,''),
(461621,113917,0,41,7881,'0',5829,-11134.08,-1988.411,762.7784,4.48057,120,0,''),
(461622,113917,0,41,7881,'0',5829,-11132.11,-1960.885,761.7577,4.29168,120,0,''),
(461623,113917,0,41,7881,'0',5829,-11122.36,-2089.121,764.812,1.10574,120,0,''),
(461624,113917,0,41,7881,'0',5829,-11107.15,-2004.878,755.7041,6.10929,120,0,''),
(461625,113917,0,41,7881,'0',5829,-11096.47,-2026.507,756.5334,1.1587,120,0,''),
(461626,113917,0,41,7881,'0',5829,-11068.24,-2215.165,762.3523,1.34884,120,0,''),
(461627,113917,0,41,7881,'0',5829,-11059.29,-1903.139,758.2563,0.78604,120,0,''),
(461628,113917,0,41,7881,'0',5829,-11051.91,-2030.731,768.0276,4.20493,120,0,''),
(461629,113917,0,41,7881,'0',5829,-11051.74,-2034.132,760.9609,1.51953,120,0,''),
(461630,113917,0,41,7881,'0',5829,-11051.55,-1925.22,751.732,5.84906,120,0,''),
(461631,113917,0,41,7881,'0',5829,-11040.42,-1992.183,763.767,2.16561,120,0,''),
(461632,113917,0,41,7881,'0',5829,-11018.74,-1836.203,765.0151,1.9605,120,0,''),
(461633,113917,0,41,7881,'0',5829,-10961.19,-1989.388,746.7953,6.1201,120,0,''),
(461634,113917,0,41,7881,'0',5829,-10930.92,-2009.333,749.3376,5.30592,120,0,'');
UPDATE `creature` SET `MovementType`=1,`spawndist`=10 WHERE `guid` BETWEEN 461617 AND 461634 AND `id`=113917;
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (7713);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,7713,'Deadwind Pass - unstable anomalies during the siege');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (7713);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7713,41,0,47,44421,8,0,'Deadwind Pass - unstable anomalies during the siege');
-- Larger quest targets above the streets within the quest POI.
-- Positions are reconstructed from the street elevations and the POI.
DELETE FROM `creature` WHERE `guid` BETWEEN 461635 AND 461650 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461635,113919,0,41,7881,'0',7713,-11131,-2024,753.634,0,30,0,''),
(461636,113919,0,41,7881,'0',7713,-11096,-2012,754.931,2.4,30,0,''),
(461637,113919,0,41,7881,'0',7713,-11124,-2008,756.285,4.8,30,0,''),
(461638,113919,0,41,7881,'0',7713,-11091,-2034,757.867,0.92,30,0,''),
(461639,113919,0,41,7881,'0',7713,-11130,-2051,755.831,3.32,30,0,''),
(461640,113919,0,41,7881,'0',7713,-11075,-2042,756.799,5.72,30,0,''),
(461641,113919,0,41,7881,'0',7713,-11082,-1990,753.53,1.84,30,0,''),
(461642,113919,0,41,7881,'0',7713,-11073,-2100,762.134,4.24,30,0,''),
(461643,113919,0,41,7881,'0',7713,-11138,-2091,755.937,0.36,30,0,''),
(461644,113919,0,41,7881,'0',7713,-11160,-1971,750.463,2.76,30,0,''),
(461645,113919,0,41,7881,'0',7713,-11101,-1933,749.047,5.16,30,0,''),
(461646,113919,0,41,7881,'0',7713,-11025,-1965,762.218,1.28,30,0,''),
(461647,113919,0,41,7881,'0',7713,-11011,-2045,756.074,3.68,30,0,''),
(461648,113919,0,41,7881,'0',7713,-11176,-2031,754.625,6.08,30,0,''),
(461649,113919,0,41,7881,'0',7713,-11231,-1998,755.224,2.2,30,0,''),
(461650,113919,0,41,7881,'0',7713,-11200,-1981,755.23,4.6,30,0,'');
UPDATE `creature` SET `MovementType`=1,`spawndist`=4 WHERE `guid` BETWEEN 461635 AND 461650 AND `id`=113919;
