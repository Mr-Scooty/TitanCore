-- Unholy diseases, Festering Wounds and their supporting talents.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_dk_outbreak','spell_dk_outbreak_miasma','spell_dk_outbreak_spread','spell_dk_virulent_plague',
 'spell_dk_virulent_eruption','spell_dk_epidemic','spell_dk_unholy_splash','spell_dk_pestilent_pustules',
 'spell_dk_festering_wound','spell_dk_festering_strike','spell_dk_scourge_strike','spell_dk_castigator');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(77575,'spell_dk_outbreak'),
(196782,'spell_dk_outbreak_miasma'),
(196780,'spell_dk_outbreak_spread'),
(191587,'spell_dk_virulent_plague'),
(191685,'spell_dk_virulent_eruption'),
(207317,'spell_dk_epidemic'),
(215969,'spell_dk_unholy_splash'),
(207267,'spell_dk_unholy_splash'),
(194917,'spell_dk_pestilent_pustules'),
(194310,'spell_dk_festering_wound'),
(85948,'spell_dk_festering_strike'),
(195758,'spell_dk_festering_strike'),
(55090,'spell_dk_scourge_strike'),
(70890,'spell_dk_scourge_strike'),
(207311,'spell_dk_scourge_strike'),
(207305,'spell_dk_castigator');

-- Critical melee spell hits, including the triggered shadow component.
DELETE FROM `spell_proc` WHERE `SpellId`=207305;
INSERT INTO `spell_proc` (`SpellId`,`SpellFamilyName`,`SpellFamilyMask1`,`SpellFamilyMask2`,`ProcFlags`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`Chance`) VALUES
(207305,15,0x08000000,0x280,16,1,2,2,2,100);
