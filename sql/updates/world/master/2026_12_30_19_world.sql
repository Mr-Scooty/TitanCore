-- Meet Khadgar by the Karazhan Gatehouse Portcullis, behind the Ulduar exit.
UPDATE `creature_template` SET `minlevel`=107,`maxlevel`=107,`unit_class`=8,`npcflag`=2,`unit_flags`=33536,`unit_flags2`=18432,`faction`=35 WHERE `entry`=101547;
DELETE FROM `creature_equip_template` WHERE `CreatureID`=101547 AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`) VALUES (101547,1,28067);
DELETE FROM `quest_greeting` WHERE `ID`=101547 AND `Type`=0;
-- BroadcastText 122692
INSERT INTO `quest_greeting` (`ID`,`Type`,`Greeting`) VALUES
(101547,0,'Our trip to Ulduar was quite eventful, but we have more work ahead of us.');
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_khadgar_at_karazhan' WHERE `entry` IN (101547);
DELETE FROM `creature` WHERE `guid` BETWEEN 461605 AND 461605 AND `map`=0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461605,101547,0,41,2562,'0',7623,-11118.4,-2007.95,47.65,4.09,120,0,'');
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN ((101547,40755));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(101547,40755);
-- Keep default spawns in view while the Council's non-cosmetic phase
-- is active. The portcullis and the rest of Deadwind Pass are shared.
DELETE FROM `phase_area` WHERE `AreaId`=41 AND `PhaseId` IN (169);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(41,169,'Deadwind Pass - retain the gatehouse during the Council chapter');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=41 AND `SourceGroup` IN (169);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,169,41,0,47,40717,74,0,'Deadwind Pass - retain the gatehouse during the Council chapter'),
(26,169,41,0,8,40755,0,1,'Deadwind Pass - retain the gatehouse during the Council chapter');
DELETE FROM `phase_area` WHERE `AreaId`=2562 AND `PhaseId` IN (7623);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(2562,7623,'Karazhan - Khadgar outside the gatehouse');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceEntry`=2562 AND `SourceGroup` IN (7623);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,7623,2562,0,47,42970,66,0,'Karazhan - Khadgar outside the gatehouse'),
(26,7623,2562,0,8,40755,0,1,'Karazhan - Khadgar outside the gatehouse');
-- The original PortLocID 3712 still leads to raid map 532.
DELETE FROM `areatrigger_scripts` WHERE `entry`=4131;
INSERT INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (4131,'at_karazhan_hiding_in_the_stacks');
DELETE FROM `instance_template` WHERE `map`=1529;
INSERT INTO `instance_template` (`map`,`parent`,`script`,`allowMount`) VALUES
(1529,0,'',0);
DELETE FROM `scenarios` WHERE `map`=1529 AND `difficulty`=12;
INSERT INTO `scenarios` (`map`,`difficulty`,`scenario_A`,`scenario_H`) VALUES
(1529,12,989,0);
