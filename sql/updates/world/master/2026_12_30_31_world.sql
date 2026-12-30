-- The Shadowsworn Harbinger's Defiled Consecration lasts eight seconds.
-- Remove only this caster's damage aura when a unit leaves the circle.
DELETE FROM `spell_areatrigger` WHERE `SpellMiscId`=5856;
INSERT INTO `spell_areatrigger` (`SpellMiscId`,`AreaTriggerId`,`TimeToTargetScale`) VALUES
(5856,10560,8000);
DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId`=10560 AND `ActionParam`=202704;
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`ActionType`,`ActionParam`,`TargetType`) VALUES
(10560,0,202704,2);
