-- Jade Forest - SI:7 Report - Fire From the Sky
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55286,55353,55354,55550);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55286,80,90),
(55353,80,90),
(55354,80,90),
(55550,80,90);

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_sully_report',`VehicleId`=1768,`spell1`=104005 WHERE `Entry` IN (55286);
UPDATE `creature_template` SET `ScriptName`='npc_jade_scope_target' WHERE `Entry` IN (55550,55589);
