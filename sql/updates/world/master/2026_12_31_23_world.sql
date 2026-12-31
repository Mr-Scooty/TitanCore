-- Jade Forest - Anduin's Decision
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (54620,56485,56486,56487,56488);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(56485,80,90),
(56486,80,90),
(56487,80,90),
(56488,80,90),
(54620,80,90);
UPDATE `quest_template_addon` SET `ScriptName`='quest_jade_anduins_decision' WHERE `ID` IN (29901);

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_anduins_decision',`npcflag`=3 WHERE `Entry` IN (56434);
