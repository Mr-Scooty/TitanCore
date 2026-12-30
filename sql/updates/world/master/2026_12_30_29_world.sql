-- Use the targets of CriteriaTreeXEffect 3621 and 3505 for the barrier
-- and Medivh's defenses. The two other templates share their displays.
UPDATE `creature_template` SET `minlevel`=1,`maxlevel`=1,`BaseAttackTime`=0,`unit_flags`=0,`unit_flags2`=0,`faction`=35,`DamageModifier`=1,`unit_class`=1,`ScriptName`=''
WHERE `entry`=101427 AND `ScriptName`='npc_ulduar_companion';
UPDATE `creature_template` SET `minlevel`=1,`maxlevel`=1,`BaseAttackTime`=0,`faction`=35,`DamageModifier`=1,`ScriptName`=''
WHERE `entry`=112535 AND `ScriptName`='npc_karazhan_scenario_protector';

UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`unit_flags`=768,`unit_flags2`=2048,`faction`=2879,`DamageModifier`=0.14,`unit_class`=8,`AIName`='',`ScriptName`='npc_ulduar_companion' WHERE `entry`=107771;
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`BaseAttackTime`=2000,`faction`=2780,`DamageModifier`=0.16,`AIName`='',`ScriptName`='npc_karazhan_scenario_protector' WHERE `entry`=112525;
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (101427,107771,112525,112535);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(107771,98,110),
(112525,98,110);
DELETE FROM `creature_equip_template` WHERE `CreatureID` IN (101427,107771) AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`,`ItemID2`,`ItemID3`) VALUES
(107771,1,28067,0,0);
-- The Ulduar conversations refer to the live companion by spawn GUID.
UPDATE `creature` SET `id`=107771 WHERE `guid`=461592 AND `map`=1579 AND `id`=101427;
DELETE FROM `conversation_actor_template` WHERE `Id`=101427 AND `CreatureId`=101427 AND `CreatureModelId`=65834;
