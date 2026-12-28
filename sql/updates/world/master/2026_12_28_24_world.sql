-- Raising the ransom. The vault is an objective, not a second quest giver.
DELETE FROM `creature_queststarter` WHERE `id`=35486 AND `quest`=14122;
UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID` BETWEEN 14121 AND 14124 AND `RewardSpell`=91203;
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~2, `VehicleId`=476, `ScriptName`='npc_kezan_vault' WHERE `entry`=35486;
UPDATE `gameobject_template` SET `ScriptName`='go_kezan_vault' WHERE `entry`=195449;
DELETE FROM `creature_text` WHERE `CreatureID`=35486 AND `GroupID` BETWEEN 0 AND 5 AND `ID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`comment`) VALUES
(35486,0,0,'Use the Amazing G-Ray!',42,100,'First Bank of Kezan Vault'),
(35486,1,0,'Use the Blastcrackers!',42,100,'First Bank of Kezan Vault'),
(35486,2,0,'Use the Ear-O-Scope!',42,100,'First Bank of Kezan Vault'),
(35486,3,0,'Use the Infinifold Lockpick!',42,100,'First Bank of Kezan Vault'),
(35486,4,0,'Use the Kaja''mite Drill!',42,100,'First Bank of Kezan Vault'),
(35486,5,0,'Vault cracked!',42,100,'First Bank of Kezan Vault');

-- Waltz Right In. The cap changes the reaction of the villa guards, but pigs can expose the player.
DELETE FROM `spell_area` WHERE `spell`=67435 AND `area`=4768 AND `quest_start`=14123;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`flags`,`quest_start_status`) VALUES (67435,4768,14123,3,8);
UPDATE `smart_scripts` SET `link`=1 WHERE `source_type`=0 AND `entryorguid`=35613 AND `id`=0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=35613 AND `id`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`action_type`,`action_param1`,`target_type`,`comment`)
VALUES (35613,0,1,61,28,67435,7,'Keensnout Potbelly - On aggro - Remove the Mook disguise');

-- Restrict the bomb to deposits. The linked trap's obsolete spell cannot spawn the lootable chunks.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=67682 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`)
VALUES (13,1,67682,31,5,195488,'Kablooey Bombs - Kaja''mite Deposit');
DELETE FROM `spell_script_names` WHERE `spell_id`=67682 AND `ScriptName`='spell_kezan_kablooey_bombs';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (67682,'spell_kezan_kablooey_bombs');

-- Slinky's cosmetic stealth can stay, but real rogue stealth hides the quest giver.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=34693 AND `ConditionValue3`=252827;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
VALUES (22,1,34693,31,1,3,34693,252827,1,'Slinky Sharpshiv - Remain visible for Waltz Right In');
