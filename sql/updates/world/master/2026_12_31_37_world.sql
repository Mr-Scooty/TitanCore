-- Jade Forest - Scouting Report - The Friend of My Enemy
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((104399,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(104399,0,870,433.8,-2030.4,49.87);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((104717,'spell_jade_riko_attack'),(104718,'spell_jade_riko_attack'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(104717,'spell_jade_riko_attack'),
(104718,'spell_jade_riko_attack');
DELETE FROM `npc_text` WHERE `ID` IN (870067);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870067,1,54447);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53026,870067));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53026,870067);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53026,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53026,0,0,'Never! Riko protect you to death!',54448,1,1);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55686,55687,55688,55692,55693,55780);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55686,80,90),
(55687,80,90),
(55688,80,90),
(55692,80,90),
(55693,80,90),
(55780,80,90);

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_riko_rescue',`VehicleId`=1799,`spell3`=104718,`spell4`=104717,`unit_flags`=0 WHERE `Entry` IN (55686);
UPDATE `creature_template` SET `ScriptName`='npc_jade_trapped_kiryn' WHERE `Entry` IN (55688);
UPDATE `creature_template` SET `ScriptName`='npc_jade_riko_ambusher' WHERE `Entry` IN (55692,55693);
