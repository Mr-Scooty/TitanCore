-- The three legacy event quests lack objective rows. Wait for the
-- enchantment, the stolen deathcharger and the prisoner's confession.
UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 0x40
WHERE `ID` IN (12842,12687,12720);

-- One focus, visual and channel target per forge on the introduction map.
-- The other two sets in TDB occupy the very same locations and phases.
DELETE FROM `creature` WHERE `map`=609 AND `id`=28481
AND `guid` IN (129836,129837,129838,130428,130429,130430);
DELETE a FROM `gameobject_addon` a INNER JOIN `gameobject` g ON g.`guid`=a.`guid`
WHERE g.`map`=609 AND g.`id` IN (191746,191747,191748)
AND g.`guid` IN (66234,66235,66236,66385,66387,66389);
DELETE FROM `gameobject` WHERE `map`=609 AND `id` IN (191746,191747,191748)
AND `guid` IN (66234,66235,66236,66385,66387,66389);

-- Invalid display overrides prevent Olrun and the Scarlet Gryphons from
-- loading. Use their creature template models.
UPDATE `creature` SET `modelid`=0 WHERE `map`=609 AND
((`id`=29047 AND `modelid`=26762) OR (`id`=28614 AND `modelid`=25579));
