-- Jade Forest - refreshing the subzone rechecks all active auras, even
-- without the autoremove flag. Allow an existing guide after the birds
-- and during ingredient selection, without summoning a new guide.
DELETE FROM `spell_area` WHERE `spell`=123331 AND `area`=5940 AND `quest_start`=0 AND `quest_end`=31130;
INSERT INTO `spell_area` (`spell`,`area`,`quest_end`,`quest_end_status`,`flags`) VALUES
(123331,5940,31130,66,0);
