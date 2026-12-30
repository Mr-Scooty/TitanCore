-- The client needs GO_FLAG_MAP_OBJECT even when the server has no VMAP
-- for the display. Older 7.3.5 extractions in particular lack the bridges.
-- Keep existing flags, factions and world effects.
INSERT INTO `gameobject_template_addon` (`entry`,`flags`) VALUES
(259041,1048576), -- Alliance battleship at Stormwind Harbor
(251513,1048576), -- Alliance battleship in transit
(251604,1048576), -- Wreck on the Broken Shore
(240211,1048576), -- Legion gateway
(242549,1048576), -- Jaina's ice bridge
(254234,1048576), -- Thrall's bridge
(246274,1048576)  -- Returning gunship
ON DUPLICATE KEY UPDATE `flags` = `flags` | 1048576;
