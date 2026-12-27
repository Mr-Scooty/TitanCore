-- Brewmaster: charge recovery, active mitigation and delayed damage.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_monk_brew_cooldown','spell_monk_ironskin_brew','spell_monk_stagger','spell_monk_stagger_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(100780,'spell_monk_brew_cooldown'),
(121253,'spell_monk_brew_cooldown'),
(115308,'spell_monk_ironskin_brew'),
(115069,'spell_monk_stagger'),
(124255,'spell_monk_stagger_damage');

-- Stagger has already passed through armor mitigation on the original hit.
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES (124255, 0x8000)
ON DUPLICATE KEY UPDATE `attributes` = `attributes` | 0x8000;
