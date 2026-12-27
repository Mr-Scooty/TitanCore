-- Chia-hui stores the player when her spell lands. Sending target list 1
-- to everyone at the inn can overwrite a different scene or a pet's data.
DELETE FROM `smart_scripts` WHERE `source_type`=2 AND `entryorguid`=7750 AND `id` IN (0,1,2);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_param1`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`target_type`,`comment`) VALUES
(7750,2,0,46,7750,86,116220,2,10,450277,60248,7,'Huo - Have Chia-hui greet the player');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=60248 AND `id` IN (5,6,10,11);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(60248,0,5,6,61,2,100,1,0,11,60245,5,'Chia-hui - Send player to Brewer Zhen'),
(60248,0,6,10,61,2,100,1,0,11,60253,5,'Chia-hui - Send player to Brewer Lin'),
(60248,0,10,11,61,2,45,1,1,11,60245,5,'Chia-hui - Signal Brewer Zhen'),
(60248,0,11,7,61,2,45,1,1,11,60253,5,'Chia-hui - Signal Brewer Lin');

-- At the end of the Mandori Gate escort, only Korga and Wei use Aysa's
-- stored player. Signal Ji and Jojo after the exchange as before.
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid`=5998603 AND `id` BETWEEN 1 AND 7;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(5998603,9,1,0,0,100,1,0,11,60042,10,'Aysa - Send player to Korga'),
(5998603,9,2,0,0,100,1,0,11,55943,10,'Aysa - Send player to Wei'),
(5998603,9,3,0,0,45,6,1,11,60042,5,'Aysa - Signal Korga'),
(5998603,9,4,26000,26000,1,3,0,1,0,0,'Aysa - Talk'),
(5998603,9,5,8000,8000,53,1,5998601,1,0,0,'Aysa - Resume escort'),
(5998603,9,6,1000,1000,45,6,3,11,59988,15,'Aysa - Signal Ji'),
(5998603,9,7,0,0,45,6,3,11,59989,15,'Aysa - Signal Jojo');
