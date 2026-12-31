-- Jade Forest - Sully's repairs at Garrosh'ar Point
-- The wreck is part of the 7.3.5 terrain. Leave room to talk to Sully at its side.
UPDATE `creature` SET `position_x`=-565,`position_y`=-1592,`position_z`=14.15,`orientation`=4.83 WHERE `guid`=465254 AND `id`=54616 AND `map`=870;
DELETE FROM `creature_addon` WHERE `guid` IN (465254);
INSERT INTO `creature_addon` (`guid`,`emote`) VALUES
(465254,69);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `Entry` IN (54616);
DELETE FROM `creature_text` WHERE (`CreatureID`,`GroupID`) IN ((54616,0),(54616,1));
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`Sound`,`BroadcastTextId`,`comment`) VALUES
(54616,0,0,'Gah, this thing''s a death trap!',12,100,0,67453,'Jade Forest'),
(54616,0,1,'Let''s see... if I just uncrank the fuel-chugger here...',12,100,0,67456,'Jade Forest'),
(54616,0,2,'I''m pretty sure this "valve" is a toenail. Goblins...',12,100,0,67458,'Jade Forest'),
(54616,0,3,'Look at this - total amateur hour! Doesn''t even have a second-stage turbine blade.',12,100,0,67463,'Jade Forest'),
(54616,0,4,'Yeesh! Me great nan could build a more reliable manifold than this. An'' she has!',12,100,0,67464,'Jade Forest'),
(54616,0,5,'Wait and see, lads. We''ll have ourselves a fine killin'' machine in no time.',12,100,0,67465,'Jade Forest'),
(54616,0,6,'Is that... a cherrywood drive-shaft? Who does that?!',12,100,0,67466,'Jade Forest'),
(54616,0,7,'Level two grappling is done. Now to tighten up level three...',12,100,0,67467,'Jade Forest'),
(54616,1,0,'%s mumbles to himself while tinkering with the shredder.',12,100,0,67459,'Jade Forest');
UPDATE `creature_text` SET `Type`=16 WHERE `CreatureID`=54616 AND `GroupID`=1 AND `BroadcastTextId`=67459;

-- This spawn alone works on the shredder. Sully at Twinspire Keep uses the same creature entry.
DELETE FROM `smart_scripts` WHERE (`entryorguid`,`source_type`) IN ((-465254,0));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(-465254,0,0,1,100,4300,6400,13000,21000,1,0,1,'Sully - Out of combat - Comment on the shredder'),
(-465254,0,1,1,100,800,1800,47000,65000,1,1,1,'Sully - Out of combat - Tinker with the shredder');
