-- Death Comes From On High (12641). Phase group 371 shares the first chapter
-- (169) with the Eye of Acherus (170). The four scan targets stay Eye-only.
-- Phase 171 has a separate set of spawns for the assault on New Avalon.
UPDATE `creature` SET `PhaseId`=0, `PhaseGroup`=371
WHERE `map`=609 AND `id` IN (28529,28530,28548,28558,28559,28560,28594)
  AND `PhaseId`=169 AND `PhaseGroup`=0;
