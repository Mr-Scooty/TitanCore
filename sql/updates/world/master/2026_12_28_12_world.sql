-- Undying Resolve. This core reads spell_proc.Cooldown in milliseconds.
-- The Val'kyr can return ten minutes after the previous rescue.
UPDATE `spell_proc` SET `Cooldown`=600000 WHERE `SpellId`=51915 AND `Cooldown`=600;
