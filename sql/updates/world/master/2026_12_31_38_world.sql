-- Jade Forest - Like Jinyu in a Barrel - the prisoner at Grookin Hill
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (56593);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56593,80,90);

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_nazgrim_anduin',`unit_flags`=33536 WHERE `Entry` IN (56593);
