-- Discard the previous scene when the quest is abandoned. A player who
-- reaches Dafeng ahead of Aysa should not keep an unfinished escort.
UPDATE `quest_template_addon` SET `ScriptName`='q_wandering_isle_escort' WHERE `ID` IN (29785,29790,29791,30767);

-- During The Horde Way, Ji faces the player's Garrosh, not another Ji.
UPDATE `smart_scripts` SET `target_param1`=62087
WHERE `entryorguid`=62081 AND `source_type`=0 AND `id` IN (7,9) AND `target_type`=11 AND `target_param1`=62081;
