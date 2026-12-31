-- The Right Tool For The Job - Ga'trul's demonic circle on the pier.
-- Replicate the object in spell 130626 (effect 171) in the same phase as the warlock.
DELETE FROM `gameobject` WHERE `guid`=305160;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(305160,215394,870,826,-833.631,-1798.49,4.64,1.60125,0.717791,0.696258,30,255,1);
