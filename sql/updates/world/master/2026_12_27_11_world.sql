-- Bidden to Greatness. A nearby copy in someone else's scene must never
-- prevent a player from getting their own party at a gate.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry` IN (115334,115336,115338,115493,115494,115495)
    AND `ConditionTypeOrReference`=29 AND `ConditionValue1` IN (59986,59988,59989);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_isle_gate_companion';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(115332,'spell_isle_gate_companion'),(115335,'spell_isle_gate_companion'),(115337,'spell_isle_gate_companion'),
(115334,'spell_isle_gate_companion'),(115336,'spell_isle_gate_companion'),(115338,'spell_isle_gate_companion'),
(115493,'spell_isle_gate_companion'),(115494,'spell_isle_gate_companion'),(115495,'spell_isle_gate_companion');
UPDATE `quest_template_addon` SET `ScriptName`='q_wandering_isle_escort' WHERE `ID`=29792;

-- Repeating paths already return to point 1. The duplicate endpoint
-- prevents the Thornbranch Scamp and Darkened Horror from starting lap 2.
DELETE FROM `waypoint_data` WHERE `id` IN (4514950,4520880) AND `point`=11;
-- Give the Plump Virmen, Shu and Horde Druid space to walk to the first node.
UPDATE `creature` SET `position_x`=469.51, `position_y`=2994.63 WHERE `map`=860 AND `guid`=451158 AND `id`=55483;
UPDATE `creature` SET `position_x`=860.85, `position_y`=4549.59 WHERE `map`=860 AND `guid`=451522 AND `id`=65105;
UPDATE `creature` SET `position_x`=498.18, `position_y`=4019.27 WHERE `map`=860 AND `guid`=451633 AND `id`=60896;
