-- Morning Breeze Village. The first ride starts on accepting the quest.
-- A player who falls or disconnects can ask Shang Xi for the wind again.
DELETE FROM `gossip_menu_option` WHERE `MenuId`=13158 AND `OptionIndex`=0;
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(13158,0,0,'I need to reach the top of the temple to leave for the Air Plateau.',54198,1,1);

-- This travel quest has no objectives and is complete as soon as it is accepted.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=13158 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,13158,0,28,29776,'Master Shang Xi - Offer another ride until Morning Breeze Village is turned in');

DELETE FROM `smart_scripts` WHERE `entryorguid`=54786 AND `source_type`=0 AND `id` IN (16,17);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(54786,0,16,17,62,13158,0,72,0,0,7,'Master Shang Xi - On Gossip Select - Close Gossip'),
(54786,0,17,0,61,0,0,85,104396,2,7,'Master Shang Xi - On Gossip Select - Invoker Cast Uplifting Draft');
