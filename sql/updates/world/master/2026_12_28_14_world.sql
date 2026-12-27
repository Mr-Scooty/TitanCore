-- A knight who used Death Gate immediately after The Light of Dawn can
-- no longer reach Browman Mill. Allow the same handoff inside Acherus.
UPDATE `spell_area` SET `quest_start`=12801, `quest_start_status`=64
WHERE `spell`=58354 AND `area`=4281 AND `quest_start`=13165 AND `quest_end` IN (13188,13189);
DELETE FROM `creature_queststarter` WHERE `id`=31084 AND `quest`=13165;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (31084,13165);

-- Keep the hostile reception in the capital and its approach. A player
-- who abandons the letter can leave that region and cast Death Gate to
-- recover it. A global silence prevented the return trip.
DELETE FROM `spell_area` WHERE `quest_start`=13165 AND
((`spell`=58530 AND `area` IN (0,12,1519) AND `quest_end`=13188) OR
 (`spell`=58551 AND `area` IN (0,14,1637) AND `quest_end`=13189));
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`racemask`) VALUES
(58530,12,13165,13188,2098253),
(58530,1519,13165,13188,2098253),
(58551,14,13165,13189,946),
(58551,1637,13165,13189,946);
