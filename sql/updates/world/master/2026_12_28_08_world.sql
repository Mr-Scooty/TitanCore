-- The masks for Chapter V and its two mutually exclusive city reactions
-- predate worgen (race 22) and goblin (race 9) death knights.
UPDATE `spell_area` SET `racemask`=`racemask` | 2097152
WHERE `quest_start`=13165 AND `quest_end`=13188 AND `spell` IN (58354,58530);
UPDATE `spell_area` SET `racemask`=`racemask` | 256
WHERE `quest_start`=13165 AND `quest_end`=13189 AND `spell` IN (58354,58551);

-- Portal to Stormwind in the retaken Ebon Hold. The gate is outside
-- Stormwind, before the first guards along the road.
DELETE FROM `spell_target_position` WHERE `ID`=58421 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(58421,0,0,-9135.02,383.6,90.66);
