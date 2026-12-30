-- The Guardian's Library. The apprentice faces six tomes and subdues
-- the two Ancient Curators and their Arcane Keeper for recalibration.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=35,`unit_flags`=768,`unit_flags2`=2048,`unit_class`=8 WHERE `entry`=101628;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=2780,`DamageModifier`=0.12,`BaseAttackTime`=2000 WHERE `entry` IN (101363,101432,101633,101792);
UPDATE `creature_template` SET `InhabitType`=4,`DamageModifier`=0.06,`unit_class`=8 WHERE `entry`=101633;
DELETE FROM `creature_equip_template` WHERE `CreatureID`=101628 AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`) VALUES (101628,1,28067);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_karazhan_library_guardian' WHERE `entry` IN (101363,101792,101432);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_karazhan_agitated_tome' WHERE `entry` IN (101633);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (101363,101432,101633,101792);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(101363,98,110),
(101432,98,110),
(101633,98,110),
(101792,98,110);
DELETE FROM `creature` WHERE `guid` BETWEEN 461615 AND 461615 AND `map`=1529;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`,`ScriptName`) VALUES
(461615,101628,1529,7969,7969,'12',0,1619.8,2371.98,232.01,5.49,120,0,'');
