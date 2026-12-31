-- Jade Forest - Battleworn Paratroopers in Tigers' Wood

-- Two pairs of landing positions in the source spawns differed only by a millimetre in height.
DELETE FROM `creature` WHERE `guid` IN (467733,467738) AND `id`=63782 AND `map`=870;
