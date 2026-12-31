-- Jade Forest - Hostile Natives - Little Lu and Sergeant Gorrok
UPDATE `gameobject_template` SET `ScriptName`='go_jade_witch_sign' WHERE `Entry` IN (209615);
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((104348,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(104348,0,870,1543.3,-1182,243.29);
DELETE FROM `npc_text` WHERE `ID` IN (870035,870036);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES
(870035,1,53799),
(870036,1,54186);
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((53013,870035),(53014,870036));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(53013,870035),
(53014,870036);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((53013,0),(53014,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(53013,0,0,'Can you help us? Our friend is injured.',53800,1,1),
(53014,0,0,'I am an orc, ma''am. Would you mind if I asked you a few questions?',54187,1,1);
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55371,55372,55373,55374,55381,55668,55669,55670,55671);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55371,80,90),
(55372,80,90),
(55373,80,90),
(55374,80,90),
(55381,80,90),
(55668,80,90),
(55669,80,90),
(55670,80,90),
(55671,80,90);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,910));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,910,'Hostile Natives - the Jade Witch''s sign');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=910 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,910,5785,0,6,469,0,0,'Hostile Natives - the Jade Witch''s sign'),
(26,910,5785,0,47,29726,10,0,'Hostile Natives - the Jade Witch''s sign'),
(26,910,5785,1,6,67,0,0,'Hostile Natives - the Jade Witch''s sign'),
(26,910,5785,1,47,29730,10,0,'Hostile Natives - the Jade Witch''s sign');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_hut_report',`VehicleId`=1774 WHERE `Entry` IN (55371);
UPDATE `creature_template` SET `ScriptName`='npc_jade_hut_report',`VehicleId`=1793 WHERE `Entry` IN (55671);
UPDATE `creature_template` SET `ScriptName`='npc_jade_witch_hut' WHERE `Entry` IN (55378,55380,55381);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304900 AND 304900;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304900,209615,870,910,-1,1539.2,-1223.78,241.279,1.6057,0,0,0.719339,0.694659,30,255,1,'');
