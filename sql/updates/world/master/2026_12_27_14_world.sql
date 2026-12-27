-- Frost Death Knight spells and the first four talent rows.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_dk_howling_blast','spell_dk_howling_blast_splash','spell_dk_obliterate','spell_dk_frost_strike',
 'spell_dk_rime','spell_dk_icecap','spell_dk_avalanche','spell_dk_abominations_might','spell_dk_remorseless_winter',
 'spell_dk_glacial_advance','spell_dk_glacial_spike');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(49184,'spell_dk_howling_blast'),
(237680,'spell_dk_howling_blast_splash'),
(49020,'spell_dk_obliterate'),
(49143,'spell_dk_frost_strike'),
(59057,'spell_dk_rime'),
(207126,'spell_dk_icecap'),
(207142,'spell_dk_avalanche'),
(207161,'spell_dk_abominations_might'),
(196771,'spell_dk_remorseless_winter'),
(194913,'spell_dk_glacial_advance'),
(195975,'spell_dk_glacial_spike');

DELETE FROM `spell_proc` WHERE `SpellId` IN (51128,59057,195621,207126,207142,207161);
INSERT INTO `spell_proc` (`SpellId`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`ProcFlags`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`) VALUES
-- Killing Machine uses the client proc rate on critical auto attacks.
(51128,0,0,0,4,0,0,2,0),
-- Rime rolls on the parent attack, never the triggered weapon spells.
(59057,15,0x8000,0x20000,16,0,2,0,0),
-- Only damage ticks of Frost Fever can generate Runic Power.
(195621,15,0,0x04000000,0x40000,1,0,0,0),
-- Both weapon attacks are triggered spells. Use the client cooldowns.
(207126,15,0x8000,0x20004,16,1,2,2,2),
(207142,0,0,0,20,1,2,2,2),
(207161,15,0,0x20000,16,1,2,2,2);

-- TDB has the eight-yard attached sphere but lacks its spell mapping.
DELETE FROM `spell_areatrigger` WHERE `SpellMiscId`=6917;
INSERT INTO `spell_areatrigger` (`SpellMiscId`,`AreaTriggerId`) VALUES (6917,11420);
