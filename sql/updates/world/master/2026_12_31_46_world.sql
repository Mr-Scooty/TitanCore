-- Jade Forest - align the Stygian Scar with the powder kegs at both ends of the deck
UPDATE `gameobject` SET `orientation`=0,`rotation0`=0,`rotation1`=0,`rotation2`=0,`rotation3`=1
WHERE `guid`=304069 AND `id`=215562 AND `map`=870;
