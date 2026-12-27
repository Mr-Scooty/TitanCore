-- The Gift That Keeps On Giving. Use the localized Legion broadcasts.
DELETE FROM `creature_text` WHERE `CreatureID` IN (28658,28845) AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Type`,`Probability`,`BroadcastTextId`,`comment`) VALUES
(28658,0,0,12,100,28938,'Gothik the Harvester - to the pit'),
(28658,0,1,12,100,28939,'Gothik the Harvester - to the pit'),
(28658,0,2,12,100,28940,'Gothik the Harvester - to the pit'),
(28658,0,3,12,100,28941,'Gothik the Harvester - to the pit'),
(28658,0,4,12,100,28942,'Gothik the Harvester - to the pit'),
(28658,0,5,12,100,28943,'Gothik the Harvester - to the pit'),
(28845,0,0,12,100,28955,'Scarlet Ghoul - transformed'),
(28845,0,1,12,100,28956,'Scarlet Ghoul - transformed'),
(28845,0,2,12,100,28957,'Scarlet Ghoul - transformed'),
(28845,0,3,12,100,28958,'Scarlet Ghoul - transformed'),
(28845,0,4,12,100,28959,'Scarlet Ghoul - transformed'),
(28845,0,5,12,100,28960,'Scarlet Ghoul - transformed');

-- The peasant and medic speak to their victim, even if attacked by a geist
-- or pet. Otherwise SmartAI looks up their lines on the attacking creature.
UPDATE `smart_scripts` SET `action_param3`=1 WHERE `source_type`=0 AND `action_type`=1 AND `target_type`=2
AND ((`entryorguid`=28557 AND `id`=0) OR (`entryorguid`=28608 AND `id`=2));
