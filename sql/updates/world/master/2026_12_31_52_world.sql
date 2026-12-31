-- These are the existing spirit healers at the graveyards linked to zone 5785.
-- The loader skips dungeon difficulty 1 on Pandaria's outdoor map.
UPDATE `creature` SET `spawnDifficulties`='0'
WHERE `map`=870 AND `id`=6491 AND `spawnDifficulties`='1'
  AND `guid` IN (456312,456313,456323,456324,456328,456330,456339,456342,456346,456348,456351,456356,456357,456359,456361,456386);

-- Use the invisible display for the Sha tendrils, gunship fires, hozen ropes
-- and the Alliance camp target. The visible models are for GM inspection.
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128
WHERE `entry` IN (56509,62536,66688,66795,66916);
