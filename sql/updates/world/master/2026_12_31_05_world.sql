-- Jade Forest - Regroup and the people of Honeydew Village
DELETE FROM `quest_template_addon` WHERE `ID` IN (31772,31773,31774,31978);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`,`NextQuestID`,`ExclusiveGroup`,`ProvidedItemCount`) VALUES
(31772,31769,0,31772,0),
(31978,31769,0,31772,0),
(31773,31769,0,0,0),
(31774,31770,0,0,0);

-- The four crash survivors
DELETE FROM `gossip_menu` WHERE (`MenuId`,`TextId`) IN ((13087,18387),(13090,18388),(13091,18389),(13098,18392));
INSERT INTO `gossip_menu` (`MenuId`,`TextId`) VALUES
(13087,18387),
(13090,18388),
(13091,18389),
(13098,18392);
DELETE FROM `gossip_menu_option` WHERE (`MenuId`,`OptionIndex`) IN ((13087,0),(13090,0),(13091,0),(13098,0));
INSERT INTO `gossip_menu_option` (`MenuId`,`OptionIndex`,`OptionIcon`,`OptionText`,`OptionBroadcastTextId`,`OptionType`,`OptionNpcFlag`) VALUES
(13087,0,0,'Snap out of it! You''re alive! Nazgrim has ordered us to report to the nearby village.',53474,1,1),
(13090,0,0,'Quit messing around and use your knife! Nazgrim wants you to report to the village immediately.',53485,1,1),
(13091,0,0,'We need to regroup, Sergeant! Go to the nearby village.',53494,1,1),
(13098,0,0,'On your feet! Nazgrim is organizing a counter-attack. We''re regrouping in the village.',53504,1,1);
UPDATE `creature` SET `PhaseId`=871 WHERE `map`=870 AND `id`=66665 AND `PhaseId`=813;
DELETE FROM `creature_template_scaling` WHERE `Entry` IN (55141,55146,55162,55170,66660,66662,66825,66838,66841,66845,66847,66848,66874,67250,67252);
INSERT INTO `creature_template_scaling` (`Entry`,`LevelScalingMin`,`LevelScalingMax`) VALUES
(55141,80,90),
(55146,80,90),
(55162,80,90),
(55170,80,90),
(66660,80,90),
(66662,80,90),
(66825,80,90),
(66838,80,90),
(66841,80,90),
(66845,80,90),
(66848,80,90),
(66874,80,90),
(66847,80,90),
(67250,80,90),
(67252,80,90);

-- Visibility and terrain
DELETE FROM `phase_area` WHERE (`AreaId`,`PhaseId`) IN ((5785,858),(5785,859),(5785,860),(5785,861),(5785,862),(5785,863),(5785,864),(5785,865),(5785,866),(5785,867),(5785,868),(5785,869),(5785,870),(5785,871));
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5785,858,'Regroup - rescue Kiryn'),
(5785,862,'Regroup - Kiryn in the village'),
(5785,859,'Regroup - rescue Rivett'),
(5785,863,'Regroup - Rivett in the village'),
(5785,860,'Regroup - rescue Gorrok'),
(5785,864,'Regroup - Gorrok in the village'),
(5785,861,'Regroup - rescue Shokia'),
(5785,865,'Regroup - Shokia in the village'),
(5785,866,'Honeydew Glade - after the gunship crash'),
(5785,867,'Honeydew Glade - Gi-Oh and Ellie'),
(5785,868,'Honeydew Glade - barrels of Honeybrew'),
(5785,869,'Honeydew Glade - hunting the prowlers'),
(5785,871,'Honeydew Village - Taran Zhu before his departure'),
(5785,870,'Honeydew Village - Zin''Jun''s comrades');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=858 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=862 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=859 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=863 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=860 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=864 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=861 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=865 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=866 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=867 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=868 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=869 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=871 AND `SourceEntry` IN (5785);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=870 AND `SourceEntry` IN (5785);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,858,5785,0,6,67,0,0,'Regroup - rescue Kiryn'),
(26,858,5785,0,8,31769,0,0,'Regroup - rescue Kiryn'),
(26,858,5785,0,8,29694,0,1,'Regroup - rescue Kiryn'),
(26,858,5785,0,48,252613,0,1,'Regroup - rescue Kiryn'),
(26,862,5785,0,6,67,0,0,'Regroup - Kiryn in the village'),
(26,862,5785,0,48,252613,0,0,'Regroup - Kiryn in the village'),
(26,862,5785,1,6,67,0,0,'Regroup - Kiryn in the village'),
(26,862,5785,1,8,29694,0,0,'Regroup - Kiryn in the village'),
(26,862,5785,1,8,29804,0,1,'Regroup - Kiryn in the village'),
(26,859,5785,0,6,67,0,0,'Regroup - rescue Rivett'),
(26,859,5785,0,8,31769,0,0,'Regroup - rescue Rivett'),
(26,859,5785,0,8,29694,0,1,'Regroup - rescue Rivett'),
(26,859,5785,0,48,252614,0,1,'Regroup - rescue Rivett'),
(26,863,5785,0,6,67,0,0,'Regroup - Rivett in the village'),
(26,863,5785,0,48,252614,0,0,'Regroup - Rivett in the village'),
(26,863,5785,1,6,67,0,0,'Regroup - Rivett in the village'),
(26,863,5785,1,8,29694,0,0,'Regroup - Rivett in the village'),
(26,863,5785,1,8,29804,0,1,'Regroup - Rivett in the village'),
(26,860,5785,0,6,67,0,0,'Regroup - rescue Gorrok'),
(26,860,5785,0,8,31769,0,0,'Regroup - rescue Gorrok'),
(26,860,5785,0,8,29694,0,1,'Regroup - rescue Gorrok'),
(26,860,5785,0,48,252615,0,1,'Regroup - rescue Gorrok'),
(26,864,5785,0,6,67,0,0,'Regroup - Gorrok in the village'),
(26,864,5785,0,48,252615,0,0,'Regroup - Gorrok in the village'),
(26,864,5785,1,6,67,0,0,'Regroup - Gorrok in the village'),
(26,864,5785,1,8,29694,0,0,'Regroup - Gorrok in the village'),
(26,864,5785,1,8,29804,0,1,'Regroup - Gorrok in the village'),
(26,861,5785,0,6,67,0,0,'Regroup - rescue Shokia'),
(26,861,5785,0,8,31769,0,0,'Regroup - rescue Shokia'),
(26,861,5785,0,8,29694,0,1,'Regroup - rescue Shokia'),
(26,861,5785,0,48,252616,0,1,'Regroup - rescue Shokia'),
(26,865,5785,0,6,67,0,0,'Regroup - Shokia in the village'),
(26,865,5785,0,48,252616,0,0,'Regroup - Shokia in the village'),
(26,865,5785,1,6,67,0,0,'Regroup - Shokia in the village'),
(26,865,5785,1,8,29694,0,0,'Regroup - Shokia in the village'),
(26,865,5785,1,8,29804,0,1,'Regroup - Shokia in the village'),
(26,866,5785,0,6,67,0,0,'Honeydew Glade - after the gunship crash'),
(26,866,5785,0,8,31769,0,0,'Honeydew Glade - after the gunship crash'),
(26,867,5785,0,6,67,0,0,'Honeydew Glade - Gi-Oh and Ellie'),
(26,867,5785,0,8,31769,0,0,'Honeydew Glade - Gi-Oh and Ellie'),
(26,867,5785,0,47,31772,74,1,'Honeydew Glade - Gi-Oh and Ellie'),
(26,867,5785,0,47,31978,74,1,'Honeydew Glade - Gi-Oh and Ellie'),
(26,868,5785,0,6,67,0,0,'Honeydew Glade - barrels of Honeybrew'),
(26,868,5785,0,47,31772,10,0,'Honeydew Glade - barrels of Honeybrew'),
(26,868,5785,1,6,67,0,0,'Honeydew Glade - barrels of Honeybrew'),
(26,868,5785,1,47,31978,10,0,'Honeydew Glade - barrels of Honeybrew'),
(26,869,5785,0,6,67,0,0,'Honeydew Glade - hunting the prowlers'),
(26,869,5785,0,8,31769,0,0,'Honeydew Glade - hunting the prowlers'),
(26,869,5785,0,8,31773,0,1,'Honeydew Glade - hunting the prowlers'),
(26,871,5785,0,6,67,0,0,'Honeydew Village - Taran Zhu before his departure'),
(26,871,5785,0,47,31774,74,1,'Honeydew Village - Taran Zhu before his departure'),
(26,871,5785,1,6,67,0,0,'Honeydew Village - Taran Zhu before his departure'),
(26,871,5785,1,47,31773,10,0,'Honeydew Village - Taran Zhu before his departure'),
(26,870,5785,0,6,67,0,0,'Honeydew Village - Zin''Jun''s comrades'),
(26,870,5785,0,8,31769,0,0,'Honeydew Village - Zin''Jun''s comrades'),
(26,870,5785,0,8,29804,0,1,'Honeydew Village - Zin''Jun''s comrades');

-- Creature interactions
UPDATE `creature_template` SET `ScriptName`='npc_jade_regroup' WHERE `Entry` IN (55141,55162,55170);
UPDATE `creature_template` SET `ScriptName`='npc_jade_regroup',`InhabitType`=4 WHERE `Entry` IN (55146);
UPDATE `creature_template` SET `ScriptName`='npc_jade_ellie' WHERE `Entry` IN (66660);
UPDATE `creature_template` SET `ScriptName`='npc_jade_gi_oh',`unit_flags`=768 WHERE `Entry` IN (66874);

-- Creatures
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 466000 AND 466051;
DELETE FROM `creature` WHERE `guid` BETWEEN 466000 AND 466051;
INSERT INTO `creature` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`,`npcflag`,`unit_flags`,`ScriptName`) VALUES
(466000,55141,870,858,-1,0,1,3031,-787,227.49,2.85,60,0,0,0,33536,''),
(466001,55146,870,859,-1,0,1,3316.67,-679.726,228.238,5.78,60,0,0,0,33536,''),
(466002,55162,870,860,-1,0,1,3110,-683,230.49,5.7,60,0,0,0,33536,''),
(466003,55170,870,861,-1,0,1,3257.62,-603.073,245.122,3.18833,60,0,0,0,33536,''),
(466004,67252,870,862,-1,0,1,3013.76,-589.922,243.291,1.59965,60,0,0,0,0,''),
(466005,67250,870,863,-1,0,1,3031.89,-532.167,249.028,3.97401,60,0,0,0,0,''),
(466006,66845,870,864,-1,0,1,3013.16,-582.3,242.97,4.0,60,0,0,0,33536,''),
(466007,66847,870,865,-1,0,1,3046.47,-559.01,248.339,2.78438,60,0,0,0,0,''),
(466008,66841,870,858,-1,0,0,3029.38,-786.842,227.636,6.20746,60,0,0,0,33536,''),
(466009,66838,870,869,-1,0,0,3078.17,-807.347,221.424,4.9399,60,0,0,0,33536,''),
(466010,66853,870,862,-1,0,0,3030.07,-787.9,227.71,0.56,60,0,0,0,33536,''),
(466011,66659,870,869,-1,0,1,3303.33,-680.009,221.656,3.61206,60,0,0,0,33536,''),
(466012,66660,870,859,-1,0,0,3319.95,-682.972,226.421,3.30964,60,0,0,0,33536,''),
(466013,66825,870,863,-1,0,1,3319.58,-681.458,225.319,2.80642,60,0,0,0,33536,''),
(466014,66662,870,867,-1,0,0,3305,-683.804,221.26,0.648277,60,0,0,0,33536,''),
(466015,66662,870,867,-1,0,0,3034.14,-781.766,227.406,0.648277,60,0,0,0,33536,''),
(466016,66848,870,866,-1,0,1,3020.09,-599.517,243.077,5.02972,60,0,0,0,33536,''),
(466017,66668,870,869,-1,0,0,2905.47,-713.808,246.097,2.12277,40,0,0,0,0,''),
(466018,66668,870,869,-1,0,0,2998.47,-723.851,229.969,5.85405,40,0,0,0,0,''),
(466019,66668,870,869,-1,0,0,3050.65,-719.322,226.457,6.28269,40,0,0,0,0,''),
(466020,66668,870,869,-1,0,0,2981.25,-752.084,236.503,4.07435,40,0,0,0,0,''),
(466021,66668,870,869,-1,0,0,3022.42,-728.706,227.359,6.09862,40,0,0,0,0,''),
(466022,66668,870,869,-1,0,0,2917.18,-686.172,242.99,3.17677,40,0,0,0,0,''),
(466023,66668,870,869,-1,0,0,3010.41,-649.722,231.874,1.51767,40,0,0,0,0,''),
(466024,66668,870,869,-1,0,0,3188.52,-725.357,233.607,1.31309,40,0,0,0,0,''),
(466025,66668,870,869,-1,0,0,3154.41,-776.939,226.926,4.60434,40,0,0,0,0,''),
(466026,66668,870,869,-1,0,0,3033.03,-791.191,227.497,2.13363,40,0,0,0,0,''),
(466027,66668,870,869,-1,0,0,3081.38,-763.966,227.978,5.57456,40,0,0,0,0,''),
(466028,66668,870,869,-1,0,0,3101,-736,230.11176,5,40,3,1,0,0,''),
(466029,66668,870,869,-1,0,0,3110,-712,230.47714,2,40,3,1,0,0,''),
(466030,66668,870,869,-1,0,0,3135,-696,228.06939,3,40,3,1,0,0,''),
(466031,66668,870,869,-1,0,0,3156,-664,227.22994,2,40,3,1,0,0,''),
(466032,66668,870,869,-1,0,0,3182,-683,228.68453,1,40,3,1,0,0,''),
(466033,66668,870,869,-1,0,0,3202,-693,232.71584,3,40,3,1,0,0,''),
(466034,66668,870,869,-1,0,0,3150,-742,228.71407,2,40,3,1,0,0,''),
(466035,66668,870,869,-1,0,0,3126,-753,228.18702,3,40,3,1,0,0,''),
(466036,66668,870,869,-1,0,0,3060,-689,227.52316,1,40,3,1,0,0,''),
(466037,66668,870,869,-1,0,0,3049,-656,232.7734,1,40,3,1,0,0,''),
(466038,66668,870,869,-1,0,0,3070,-630,233.56518,0,40,3,1,0,0,''),
(466039,66668,870,869,-1,0,0,3183,-603,232.41311,0,40,3,1,0,0,''),
(466040,66668,870,869,-1,0,0,3284,-632,230.27065,4,40,3,1,0,0,''),
(466041,66668,870,869,-1,0,0,3250,-717,226.01437,3,40,3,1,0,0,''),
(466042,66238,870,813,-1,0,0,2979.32,-585.727,243.793,0.343633,60,0,0,0,0,''),
(466043,66219,870,813,-1,0,1,3009.5,-535.023,248.14,1.58294,60,0,0,0,0,''),
(466044,66236,870,813,-1,0,0,3031.38,-538.882,249.111,4.53998,60,0,0,0,0,''),
(466045,66223,870,813,-1,0,0,3011.33,-578.153,243.164,4.04307,60,0,0,0,0,''),
(466046,66228,870,813,-1,0,0,2985.26,-603.356,243.025,3.96351,60,0,0,0,0,''),
(466047,66230,870,813,-1,0,0,3042.75,-552.809,248.227,3.7514,60,0,0,0,0,''),
(466048,66265,870,813,-1,0,0,3007.19,-605.196,243.79,0.138562,60,0,0,0,0,''),
(466049,66227,870,813,-1,0,0,2924.92,-510.59,268.939,1.00871,60,0,0,0,0,''),
(466050,55054,870,870,-1,0,1,3012.33,-541.307,248.209,4.25842,60,0,0,1,33536,''),
(466051,55403,870,813,-1,0,0,2835.94,-722.583,259.978,0.426979,60,0,0,0,33536,'');
INSERT INTO `creature_addon` (`guid`,`mount`,`bytes1`,`bytes2`,`emote`,`aiAnimKit`,`auras`) VALUES
(466000,0,7,1,0,0,NULL),
(466001,0,0,1,0,0,'131129 131372'),
(466002,0,8,1,0,0,NULL),
(466003,0,1,1,0,0,NULL);

-- Gameobjects
DELETE FROM `gameobject` WHERE `guid` BETWEEN 304400 AND 304447;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`) VALUES
(304400,215695,870,868,-1,3091.93,-773.68,228.515,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304401,215695,870,868,-1,3208.03,-724.644,237.183,3.10011,0,0,0.999785,0.02074,30,255,1,'go_jade_honeybrew'),
(304402,215695,870,868,-1,3091.07,-678.422,229.263,4.95456,0,0,0.616518,-0.787341,30,255,1,'go_jade_honeybrew'),
(304403,215695,870,868,-1,3024.65,-768.721,231.465,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304404,215695,870,868,-1,3139.55,-727.922,227.353,1.58598,0,0,0.712455,0.701718,30,255,1,'go_jade_honeybrew'),
(304405,215695,870,868,-1,3133.16,-667.156,227.711,1.45378,0,0,0.664549,0.747245,30,255,1,'go_jade_honeybrew'),
(304406,215695,870,868,-1,3095.55,-766.458,228.872,4.79604,0,0,0.676922,-0.736055,30,255,1,'go_jade_honeybrew'),
(304407,215695,870,868,-1,2947.1,-674.783,236.525,4.51764,0,0,0.772503,-0.635012,30,255,1,'go_jade_honeybrew'),
(304408,215695,870,868,-1,3082.73,-743.304,230.703,2.2889,0,0,0.910483,0.413547,30,255,1,'go_jade_honeybrew'),
(304409,215695,870,868,-1,3132.21,-735.214,228.056,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304410,215695,870,868,-1,3134,-675.458,228.885,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304411,215695,870,868,-1,3186.88,-702.422,232.501,4.20797,0,0,0.861191,-0.508282,30,255,1,'go_jade_honeybrew'),
(304412,215695,870,868,-1,3060.57,-787.891,227.988,0.051872,0,0,0.025933,0.999664,30,255,1,'go_jade_honeybrew'),
(304413,215695,870,868,-1,3063.32,-694.887,226.773,4.31128,0,0,0.833798,-0.552069,30,255,1,'go_jade_honeybrew'),
(304414,215695,870,868,-1,3065.8,-687.712,228.136,4.51764,0,0,0.772503,-0.635012,30,255,1,'go_jade_honeybrew'),
(304415,215695,870,868,-1,2967.19,-692.191,234.387,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304416,215695,870,868,-1,2958.64,-696.059,237.598,5.63223,0,0,0.319761,-0.947498,30,255,1,'go_jade_honeybrew'),
(304417,215695,870,868,-1,3075.58,-704.509,225.427,2.89948,0,0,0.992682,0.120761,30,255,1,'go_jade_honeybrew'),
(304418,215695,870,868,-1,3224.55,-718.29,236.633,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304419,215695,870,868,-1,3013.74,-750.149,231.503,5.63223,0,0,0.319761,-0.947498,30,255,1,'go_jade_honeybrew'),
(304420,215695,870,868,-1,3183.44,-710.849,232.494,2.67015,0,0,0.972346,0.233544,30,255,1,'go_jade_honeybrew'),
(304421,215695,870,868,-1,3126.05,-679.184,228.29,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304422,215695,870,868,-1,3112.54,-772.215,228.908,0.051872,0,0,0.025933,0.999664,30,255,1,'go_jade_honeybrew'),
(304423,215695,870,868,-1,2985.92,-745.288,233.868,0.30422,0,0,0.151524,0.988454,30,255,1,'go_jade_honeybrew'),
(304424,215695,870,868,-1,3088.49,-638.865,233.063,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304425,215695,870,868,-1,2988.9,-719.972,232.08,5.63223,0,0,0.319761,-0.947498,30,255,1,'go_jade_honeybrew'),
(304426,215695,870,868,-1,3148.27,-735.825,227.414,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304427,215695,870,868,-1,3083.84,-703.734,225.379,0.469222,0,0,0.232465,0.972605,30,255,1,'go_jade_honeybrew'),
(304428,215695,870,868,-1,3003.75,-774.642,232.44,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304429,215695,870,868,-1,3217.5,-528.021,236.55,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304430,215695,870,868,-1,3248.05,-628.167,230.335,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304431,215695,870,868,-1,3197.77,-590.743,232.85,0.343437,0,0,0.170876,0.985293,30,255,1,'go_jade_honeybrew'),
(304432,215695,870,868,-1,3235.62,-573.002,233.609,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304433,215695,870,868,-1,3242.59,-557.811,236.55,5.22814,0,0,0.503394,-0.864057,30,255,1,'go_jade_honeybrew'),
(304434,215695,870,868,-1,3284.57,-540.378,238.333,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304435,215695,870,868,-1,3188.13,-564.122,232.31,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304436,215695,870,868,-1,3218.49,-577.061,232.313,5.22814,0,0,0.503394,-0.864057,30,255,1,'go_jade_honeybrew'),
(304437,215695,870,868,-1,3252.84,-620.519,231.494,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304438,215695,870,868,-1,3263.38,-550.826,236.55,5.22814,0,0,0.503394,-0.864057,30,255,1,'go_jade_honeybrew'),
(304439,215695,870,868,-1,3225.74,-510.142,237.487,2.85187,0,0,0.989526,0.144355,30,255,1,'go_jade_honeybrew'),
(304440,215695,870,868,-1,3275.27,-512.856,235.43,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304441,215695,870,868,-1,3032.33,-800.648,229.822,0.316096,0,0,0.157391,0.987536,30,255,1,'go_jade_honeybrew'),
(304442,215695,870,868,-1,2990.75,-768.174,233.97,5.10244,0,0,0.556671,-0.830733,30,255,1,'go_jade_honeybrew'),
(304443,215692,870,866,-1,3035.82,-777.55,227.4,4.96805,0,0,0.611194,-0.791481,30,255,1,''),
(304444,215692,870,866,-1,3036.94,-781.109,227.791,6.06838,0,0,0.107196,-0.994238,30,255,1,''),
(304445,215692,870,866,-1,3307.8,-683.148,221.572,6.06838,0,0,0.107196,-0.994238,30,255,1,''),
(304446,215692,870,866,-1,3306.31,-681.266,221.788,4.96805,0,0,0.611194,-0.791481,30,255,1,''),
(304447,210804,870,813,-1,2999.52,-539.365,248.213,5.10026,0,0,-0.557575,0.830126,30,255,1,'');
