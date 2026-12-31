-- Jade Forest - If These Stones Could Speak
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((123544,'spell_jade_monolith'),(123589,'spell_jade_monolith'),(123590,'spell_jade_monolith'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123589,'spell_jade_monolith'),
(123544,'spell_jade_monolith'),
(123590,'spell_jade_monolith');
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`) IN ((13,2,123542),(13,2,123545),(13,2,123602));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,2,123542,31,3,63217,'Circle of Bone - ping Cho'),
(13,2,123602,31,3,63217,'Circle of Bone - ping Cho'),
(13,2,123545,31,3,63217,'Circle of Bone - ping Cho');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (123623);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,123623,0,31,3,63217,'Jade Forest - Ping Cho - Monolith 02');
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((123623,'spell_jade_stones_read'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123623,'spell_jade_stones_read');
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (63279);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(63279,80,90);
DELETE FROM `spell_target_position` WHERE (`ID`,`EffectIndex`) IN ((123602,0),(123603,0));
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`) VALUES
(123602,0,870,2083,-672,357.48),
(123603,0,870,2081,-688,354.65);
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((124390,'spell_jade_scent_of_blood'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(124390,'spell_jade_scent_of_blood');

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,940));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,940,'Circle of Bone - the monoliths');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=940 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,940,5785,0,6,67,0,0,'Circle of Bone - the monoliths'),
(26,940,5785,0,47,31134,8,0,'Circle of Bone - the monoliths');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_bloodthirsty_saurok' WHERE `Entry` IN (63279);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304972 AND 304974;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304972,212925,870,940,-1,2080.67,-686.859,354.743,0.767944,0,0,0.374606,0.927184,30,255,1,''),
(304973,212926,870,940,-1,2084.96,-705.205,354.517,5.75086,0,0,0.263031,-0.964787,30,255,1,''),
(304974,212924,870,940,-1,2062.29,-682.786,354.743,2.00713,0,0,0.843392,0.537299,30,255,1,'');
