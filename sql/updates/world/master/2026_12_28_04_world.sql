-- Bloody Breakout. Koltira only raises his Anti-Magic Zone once he has
-- reached the defense point. Allow another knight to start after his escape.
UPDATE `creature_addon` SET `auras`=NULL WHERE `guid`=130354 AND `auras`='52894';
UPDATE `creature` SET `spawntimesecs`=30 WHERE `map`=609 AND `id`=28912 AND `guid`=130354;
