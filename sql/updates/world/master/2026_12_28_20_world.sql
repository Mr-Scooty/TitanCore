-- Gnomeregan and New Tinkertown
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN
((46268,27671),(42396,31135),(63238,31137),(42396,41217),(103614,41218));
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(42396,31135),(63238,31137),(42396,41217),(103614,41218);

-- The survivors are rescue targets. Carvo offers See to the Survivors.
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~2 WHERE `entry` IN (46268,42645,42224);
UPDATE `smart_scripts` SET `event_param1`=27671 WHERE `entryorguid`=47250 AND `source_type`=0 AND `id`=0 AND `event_param1`=28171;

-- Xi is in the same phase as Nevin and the other trainers.
UPDATE `creature` SET `PhaseId`=0 WHERE `guid`=452565 AND `id`=63238 AND `PhaseId`=169;

UPDATE `creature_template` SET `ScriptName`='npc_sanitron_500' WHERE `entry`=46185;
UPDATE `creature_template` SET `ScriptName`='npc_gs_9x_multi_bot' WHERE `entry`=42598;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=46185 AND `SourceEntry`=86106;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(18,46185,86106,9,27635,'Sanitron 500 - Only board during Decontamination');

-- Makeshift Cage sends data (1,1) to its prisoner when the door opens.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=42645;
DELETE FROM `smart_scripts` WHERE `entryorguid`=42645 AND `source_type`=0 AND `id` BETWEEN 0 AND 3;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`target_type`,`target_y`,`comment`) VALUES
(42645,0,0,1,38,1,1,1,0,1,0,'Captured Demolitionist - On release - Thank rescuer'),
(42645,0,1,2,61,0,0,59,1,1,0,'Captured Demolitionist - On release - Run'),
(42645,0,2,3,61,0,0,114,0,1,12,'Captured Demolitionist - On release - Leave cage'),
(42645,0,3,0,61,0,0,41,4000,1,0,'Captured Demolitionist - On release - Despawn');

-- Finishin' the Job. Let the goober grant the objective and start the
-- existing powder keg sequence only on a successful activation.
UPDATE `gameobject_template` SET `Data1`=26318,`AIName`='SmartGameObjectAI' WHERE `entry`=204042;
DELETE FROM `smart_scripts` WHERE `entryorguid`=204042 AND `source_type`=1 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_param1`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(204042,1,0,70,2,45,1,1,19,42739,20,'Detonator - On activation - Signal Frostmane Hold Target');

-- Down with Crushcog!
UPDATE `creature_template` SET `ScriptName`='npc_mekkatorque_iceflow_lake' WHERE `entry`=42849;
UPDATE `creature_template` SET `ScriptName`='npc_razlo_crushcog' WHERE `entry`=42839;
UPDATE `creature_template` SET `ScriptName`='npc_crushcog_orbital_target' WHERE `entry`=42929;

-- Mekkatorque's periodic attack is an area spell with an entry target.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=80220;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,80220,31,3,42839,'Mekkatorque - Damage Razlo Crushcog');

-- The pool and eruption belong to the geyser and disappear with it.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=42563;
DELETE FROM `smart_scripts` WHERE `entryorguid`=42563 AND `source_type`=0 AND `id` IN (0,1);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(42563,0,0,11,0,0,0,0,50,203975,1,'Toxic Pool - On spawn - Summon pool'),
(42563,0,1,1,1000,5000,6000,9000,11,79391,1,'Toxic Pool - Out of combat - Toxic Eruption');

-- Keep the boulder door with its gameobject_addon. The other copies occupy
-- exactly the same spot, leaving a closed door over the animated one.
DELETE FROM `gameobject` WHERE `id`=204047 AND `map`=0 AND `guid` IN
(201115,201264,201299,202621,203010,203184,203603,203844,203845,203853,204161,204578,206350,209447,
 210340,212211,212232,212604,214921,214924,214932,214949,216077,216083,216119,217063,219766);
UPDATE `gameobject` SET `state`=1 WHERE `guid`=200360 AND `id`=204047;

-- The area spell must never retrigger the detonator or toggle the door.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=79695;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,79695,31,5,204041,'Trigger Powder Keg Explosions - Only activate Powder Kegs');

-- Trigger the boulders and impacts with the blast. The existing action
-- list 4273900 casts Dusty Explosion and resets the door after nine seconds.
UPDATE `smart_scripts` SET `link`=4 WHERE `source_type`=0 AND `entryorguid`=42739 AND `id`=2;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=42739 AND `id` IN (4,5);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(42739,0,4,5,61,9,0,0,20,204047,10,'Frostmane Hold Target - On detonation - Activate Collapsing Boulders'),
(42739,0,5,3,61,45,1,1,11,42894,15,'Frostmane Hold Target - On detonation - Signal Trogg Tunnels');
UPDATE `smart_scripts` SET `event_type`=38,`event_param1`=1,`event_param2`=1,`event_param3`=0,`event_param4`=0,
`comment`='Trogg Tunnel - On detonation - Cast Boulder Impact'
WHERE `entryorguid`=42894 AND `source_type`=0 AND `id`=0 AND `action_param1`=80054;

-- Jarvi announces the victory in Brewnall. Use the localized client lines
-- and a temporary High Tinker, independent of the encounter at Iceflow Lake.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (42353,42797);
DELETE FROM `creature_text` WHERE `CreatureID` IN (42353,42797) AND `GroupID`=0 AND `ID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`) VALUES
(42353,0,0,'',14,100,42801,'Jarvi Shadowstep - Down with Crushcog!'),
(42797,0,0,'',12,100,42999,'High Tinker Mekkatorque - Down with Crushcog!');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=42353 AND `id` IN (0,1)) OR (`entryorguid`=42797 AND `id`=0));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(42353,0,0,1,20,0,26364,0,1,0,0,0,7,0,0,0,0,'Jarvi Shadowstep - On quest reward - Announce victory'),
(42353,0,1,0,61,0,0,0,12,42797,3,14000,8,-5377.3,305.3,393.8,4.7,'Jarvi Shadowstep - On quest reward - Summon High Tinker Mekkatorque'),
(42797,0,0,0,1,1,4500,4500,1,0,0,0,1,0,0,0,0,'High Tinker Mekkatorque - On arrival - Address the village');

-- The Hunter guide was introducing Muffinus and despawning five points early.
UPDATE `smart_scripts` SET `event_param1`=13 WHERE `source_type`=0 AND `entryorguid`=103618 AND `id`=3 AND `event_type`=40 AND `event_param2`=103618;

-- Some turn-in markers were still pointing to old positions. Keep objective
-- polygons intact and move only the affected single-point destinations.
UPDATE `quest_poi_points` p
JOIN `quest_poi` b ON b.`QuestID`=p.`QuestID` AND b.`Idx1`=p.`Idx1`
JOIN `creature_questender` e ON e.`quest`=p.`QuestID`
JOIN `creature` c ON c.`id`=e.`id` AND c.`map`=b.`MapID`
SET p.`X`=ROUND(c.`position_x`),p.`Y`=ROUND(c.`position_y`)
WHERE p.`QuestID` IN (26197,26206,26284,26285,26329,31135) AND b.`ObjectiveIndex`=-1 AND p.`Idx2`=0;
