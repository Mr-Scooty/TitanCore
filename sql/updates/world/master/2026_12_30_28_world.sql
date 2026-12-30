-- The introduction uses absolute levels. With expansion -1 ObjectMgr
-- treats minlevel and maxlevel as offsets from the current level cap.
UPDATE `creature_template` SET `HealthScalingExpansion`=6
WHERE `HealthScalingExpansion`=-1 AND `minlevel` >= 100 AND `entry` IN
(100395,100428,100429,100454,100456,100457,100458,100460,100754,100973,
 100974,100975,100977,100978,100979,100980,100981,101449,102554,108916);

-- The scenario display (73182) is absent from 26972. Use Baine's
-- standard Legion display, also used by his 7.3.5 entry 129914.
UPDATE `creature_template` SET `modelid1`=30272 WHERE `entry`=90710 AND `modelid1`=73182;
