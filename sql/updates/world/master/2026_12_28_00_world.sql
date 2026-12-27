-- Havenshire. Deliver Stolen Horse targets Salanar himself. A nearby
-- creature condition alone also matches the other units standing by him.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=52264;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,52264,31,3,28653,'Deliver Stolen Horse - target Salanar the Horseman');

UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=28605;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (28605,28606,28607) AND `SourceEntry`=52263;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(18,28605,52263,9,12680,'Havenshire Stallion - require Grand Theft Palomino'),
(18,28606,52263,9,12680,'Havenshire Mare - require Grand Theft Palomino'),
(18,28607,52263,9,12680,'Havenshire Colt - require Grand Theft Palomino');

-- The phase ends when the charger is delivered. Salanar in the ordinary
-- phase must be available for turn-in even after a logout or an area change.
UPDATE `spell_area` SET `quest_start_status`=8 WHERE `spell`=52693 AND `area`=4298 AND `quest_start`=12687;

-- The mount now summons and tracks its own rider. Remove the extra riders.
DELETE FROM `vehicle_template_accessory` WHERE `entry`=28782 AND `accessory_entry`=28768;
DELETE ca FROM `creature_addon` ca INNER JOIN `creature` c USING (`guid`)
WHERE c.`id`=28768 AND c.`map`=609 AND c.`PhaseId`=174;
DELETE FROM `creature` WHERE `id`=28768 AND `map`=609 AND `PhaseId`=174;
UPDATE `creature_template` SET `ScriptName`='npc_acherus_deathcharger' WHERE `entry`=28782;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=28782 AND `SourceEntry`=52280 AND `ConditionTypeOrReference`=34;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(18,28782,52280,34,1,248,'Unbound Charger - must be neutral or friendly after the rider dies');

-- Only one copy of the mailbox. Keep it and the arrows in the first chapter.
DELETE FROM `gameobject` WHERE `map`=609 AND `guid`=66358 AND `id`=190917;
UPDATE `gameobject` SET `PhaseId`=169 WHERE `map`=609 AND `id` IN (190917,190691) AND `PhaseId`=0 AND `PhaseGroup`=0;
