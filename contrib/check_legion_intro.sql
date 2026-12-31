-- Read-only checks for the Alliance introduction and Elysiana's recollections.
-- Run against the updated world database. Each result set should be empty.
-- A zero NPC starter indicates a spell, letter or board offer. Objective
-- tuples contain type, object, amount and flags, ordered by storage index.
WITH route (quest_id, starter, ender, previous_id, next_id, start_item, source_spell, reward_spell, objectives) AS
(
    SELECT 40519, 0, 107934, 0, 42782, 132120, 0, 0, '' -- The Legion Returns
    UNION ALL SELECT 42782, 107934, 108916, 40519, 42740, 0, 0, 227516, '0:108787:1:0,0:108788:1:0,0:108789:1:0,0:108722:1:0'
    UNION ALL SELECT 42740, 108916, 100395, 42782, 40517, 0, 0, 0, '0:90918:1:2,0:108920:1:0'
    UNION ALL SELECT 40517, 100395, 100429, 0, 0, 132251, 197678, 200891, '0:100696:1:4,0:100454:1:28,0:100419:1:0'
    UNION ALL SELECT 40593, 100675, 100973, 40517, 44120, 0, 0, 0, '0:111585:1:0,0:100993:5:2,2:246706:1:0,2:246707:1:0'
    UNION ALL SELECT 44120, 100973, 101004, 40593, 44663, 0, 0, 228347, ''
    UNION ALL SELECT 44663, 101004, 111109, 0, 0, 0, 0, 0, '0:114506:1:0,0:113762:1:4'
    UNION ALL SELECT 40717, 0, 113637, 0, 0, 0, 232603, 226782, '0:113762:1:4,0:113584:1:0,0:113586:1:2'
    UNION ALL SELECT 42970, 113655, 101547, 0, 40755, 0, 0, 0, '0:109962:1:2,0:113677:1:0,0:113683:1:2,0:113842:1:2'
    UNION ALL SELECT 40755, 101547, 113836, 42970, 0, 0, 0, 215606, '1:140635:1:0'
    UNION ALL SELECT 44182, 0, 113986, 40755, 44421, 0, 232604, 0, '0:113762:1:4'
    UNION ALL SELECT 44421, 113986, 113986, 44182, 44500, 141411, 0, 0, '0:113919:4:0'
    UNION ALL SELECT 44500, 113986, 113986, 44421, 44184, 0, 0, 229730, '0:114097:1:0'
    UNION ALL SELECT 44184, 113986, 111109, 0, 0, 0, 0, 0, '0:114506:1:0,0:113762:1:4'
)
SELECT 'Quest chain or objective mismatch' AS problem, r.quest_id, q.LogTitle
FROM route r
LEFT JOIN quest_template q ON q.ID = r.quest_id
LEFT JOIN quest_template_addon a ON a.ID = r.quest_id
WHERE q.ID IS NULL OR COALESCE(a.PrevQuestID, 0) <> r.previous_id OR q.RewardNextQuest <> r.next_id
   OR q.StartItem <> r.start_item OR COALESCE(a.SourceSpellID, 0) <> r.source_spell OR q.RewardSpell <> r.reward_spell
   OR (r.starter <> 0 AND NOT EXISTS (SELECT 1 FROM creature_queststarter WHERE quest = r.quest_id AND id = r.starter))
   OR NOT EXISTS (SELECT 1 FROM creature_questender WHERE quest = r.quest_id AND id = r.ender)
   OR COALESCE((SELECT GROUP_CONCAT(CONCAT_WS(':', Type, ObjectID, Amount, Flags) ORDER BY StorageIndex, ID)
                FROM quest_objectives WHERE QuestID = r.quest_id), '') <> r.objectives;

-- A new arrival goes to 44663. A returning player may already own 44184.
WITH branches (quest_id, alternate_id, gate) AS
(
    SELECT 44663, 44184, 44120
    UNION ALL SELECT 44184, 44663, 44659
    UNION ALL SELECT 44184, 44663, 44500
)
SELECT 'In the Blink of an Eye eligibility' AS problem, quest_id, gate
FROM branches b
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c JOIN conditions a
        ON a.SourceTypeOrReferenceId = c.SourceTypeOrReferenceId AND a.SourceEntry = c.SourceEntry AND a.ElseGroup = c.ElseGroup
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceEntry = b.quest_id AND c.ConditionTypeOrReference = 8
      AND c.ConditionValue1 = b.gate AND c.NegativeCondition = 0 AND a.ConditionTypeOrReference = 47
      AND a.ConditionValue1 = b.alternate_id AND a.ConditionValue2 = 74 AND a.NegativeCondition = 1
);

WITH entrances (map_id, instance_script, scenario, dungeon) AS
(
    SELECT 1460, 'instance_broken_shore', 786, 908
    UNION ALL SELECT 1579, 'instance_secrets_of_ulduar', 1125, 1248
    UNION ALL SELECT 1529, 'instance_quest_for_the_pillars', 989, 1347
)
SELECT 'Scenario setup' AS problem, e.*
FROM entrances e
LEFT JOIN instance_template i ON i.map = e.map_id
LEFT JOIN scenarios s ON s.map = e.map_id AND s.difficulty = 12
LEFT JOIN lfg_dungeon_template l ON l.dungeonId = e.dungeon
WHERE i.map IS NULL OR i.script <> e.instance_script OR s.map IS NULL OR s.scenario_A <> e.scenario
   OR l.dungeonId IS NULL OR (e.map_id = 1460 AND s.scenario_H <> 1189);

-- A spawn-specific AI overrides its template. The beach spires and the
-- siege weapons use the same vehicle entry with different scripts.
WITH actors (map_id, phase_id, entry, qty, script) AS
(
    SELECT 0, 6666, 107934, 1, 'npc_legion_recruiter_lee'
    UNION ALL SELECT 0, 6666, 108747, 1, 'npc_legion_harbor_duelist'
    UNION ALL SELECT 0, 6666, 108916, 1, 'npc_legion_harbor_recruit'
    UNION ALL SELECT 0, 6821, 108920, 1, 'npc_legion_captain_angelica'
    UNION ALL SELECT 1460, 0, 101084, 1, 'npc_broken_shore_crew'
    UNION ALL SELECT 1460, 0, 101086, 1, 'npc_broken_shore_crew'
    UNION ALL SELECT 1460, 0, 108921, 1, 'npc_broken_shore_crew'
    UNION ALL SELECT 1460, 0, 108921, 5, 'npc_broken_shore_casualty'
    UNION ALL SELECT 1460, 0, 90686, 34, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 91588, 1, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 109586, 1, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 109587, 1, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 109494, 3, 'npc_broken_shore_spire'
    UNION ALL SELECT 1460, 0, 109494, 3, ''
    UNION ALL SELECT 1460, 0, 90705, 1, 'npc_broken_shore_arganoth'
    UNION ALL SELECT 1460, 0, 90713, 1, 'npc_broken_shore_alliance'
    UNION ALL SELECT 1460, 0, 90714, 1, 'npc_broken_shore_alliance'
    UNION ALL SELECT 1460, 0, 90716, 1, 'npc_broken_shore_alliance'
    UNION ALL SELECT 1460, 0, 90717, 1, 'npc_broken_shore_alliance'
    UNION ALL SELECT 1460, 0, 90525, 8, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 101667, 8, 'npc_broken_shore_shielded_anchor'
    UNION ALL SELECT 1460, 0, 100959, 11, 'npc_broken_shore_cannon'
    UNION ALL SELECT 1460, 0, 102697, 1, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 102698, 1, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 102699, 1, 'npc_broken_shore_demon'
    UNION ALL SELECT 1460, 0, 91951, 1, ''
    UNION ALL SELECT 1460, 0, 90708, 1, 'npc_broken_shore_horde'
    UNION ALL SELECT 1460, 0, 90709, 1, 'npc_broken_shore_horde'
    UNION ALL SELECT 1460, 0, 90710, 1, 'npc_broken_shore_horde'
    UNION ALL SELECT 1460, 0, 90711, 1, 'npc_broken_shore_horde'
    UNION ALL SELECT 1460, 0, 90544, 1, 'npc_broken_shore_krosus'
    UNION ALL SELECT 1460, 0, 94276, 1, 'npc_broken_shore_guldan'
    UNION ALL SELECT 0, 7053, 100395, 1, ''
    UNION ALL SELECT 0, 7053, 100696, 1, ''
    UNION ALL SELECT 0, 5513, 100429, 1, 'npc_fallen_lion_anduin'
    UNION ALL SELECT 0, 7510, 100675, 1, 'npc_demons_among_us_jace'
    UNION ALL SELECT 0, 5552, 100993, 28, 'npc_stormwind_felblade_assassin'
    UNION ALL SELECT 0, 5554, 100973, 1, ''
    UNION ALL SELECT 0, 169, 101004, 1, ''
    UNION ALL SELECT 0, 7715, 113986, 1, 'npc_dalaran_khadgar'
    UNION ALL SELECT 1220, 7554, 111109, 1, 'npc_dalaran_auldbridge'
    UNION ALL SELECT 1220, 0, 113873, 1, 'npc_archivist_elysiana'
    UNION ALL SELECT 0, 7555, 101425, 1, 'npc_council_khadgar'
    UNION ALL SELECT 0, 7561, 101426, 1, 'npc_council_khadgar'
    UNION ALL SELECT 0, 7621, 113637, 1, ''
    UNION ALL SELECT 0, 7625, 113655, 1, 'npc_diamond_king_brann'
    UNION ALL SELECT 1579, 0, 106685, 1, ''
    UNION ALL SELECT 1579, 0, 107771, 1, 'npc_ulduar_companion'
    UNION ALL SELECT 1579, 0, 106691, 1, 'npc_ulduar_companion'
    UNION ALL SELECT 1579, 0, 106697, 1, 'npc_ulduar_companion'
    UNION ALL SELECT 0, 7623, 101547, 1, 'npc_khadgar_at_karazhan'
    UNION ALL SELECT 1529, 0, 101159, 1, 'npc_karazhan_scenario_khadgar'
    UNION ALL SELECT 1529, 0, 101407, 2, 'npc_mark_of_the_kirin_tor'
    UNION ALL SELECT 0, 7624, 113836, 1, ''
    UNION ALL SELECT 0, 5829, 113917, 18, ''
    UNION ALL SELECT 0, 7713, 113919, 16, ''
    UNION ALL SELECT 0, 7715, 114099, 1, ''
)
SELECT 'Creature or AI mismatch' AS problem, a.*
FROM actors a
WHERE a.qty <> (
    SELECT COUNT(*) FROM creature c JOIN creature_template t ON t.entry = c.id
    WHERE c.map = a.map_id AND c.PhaseId = a.phase_id AND c.id = a.entry
      AND COALESCE(NULLIF(c.ScriptName, ''), t.ScriptName) = a.script
      AND t.maxlevel + IF(t.HealthScalingExpansion = -1, 110, 0) <= 115
      AND EXISTS (SELECT 1 FROM creature_model_info m WHERE m.DisplayID = t.modelid1)
);

-- Medivh's Arcane Protector is summoned when the memory ends.
SELECT 'Arcane Protector' AS problem
WHERE NOT EXISTS (
    SELECT 1 FROM creature_template t JOIN creature_template_scaling s ON s.Entry = t.entry
    WHERE t.entry = 112525 AND t.ScriptName = 'npc_karazhan_scenario_protector'
      AND t.faction = 2780 AND s.LevelScalingMin = 98 AND s.LevelScalingMax = 110
);

SELECT 'Level offset applied to absolute NPC level' AS problem, entry, name, maxlevel
FROM creature_template
WHERE HealthScalingExpansion = -1 AND maxlevel > 5 AND entry IN
    (100395,100428,100429,100454,100456,100457,100458,100460,100754,100973,
     100974,100975,100977,100978,100979,100980,100981,101449,102554,108916);

-- Flying Dalaran shares its zone with the existing ground-level graveyard.
SELECT 'Dalaran graveyard links' AS problem WHERE (
    SELECT COUNT(*) FROM graveyard_zone WHERE Faction = 0 AND (ID, GhostZone) IN ((36,41),(5734,41),(5223,7502))
) <> 3
UNION ALL SELECT 'Deadwind graveyard phase' WHERE NOT EXISTS (
    SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId = 27 AND SourceEntry = 5734
        AND ConditionTypeOrReference = 26 AND ConditionValue1 = 5829 AND NegativeCondition = 0
)
UNION ALL SELECT 'Dalaran spirit healers' WHERE (
    SELECT COUNT(*) FROM creature WHERE id = 6491 AND (guid, map, phaseUseFlags, phaseId) IN
        ((461653,1220,1,0),(461654,0,0,5829))
) <> 2;

WITH objects (map_id, phase_id, entry, qty, script) AS
(
    SELECT 0, 6666, 251195, 1, ''
    UNION ALL SELECT 0, 6666, 251234, 1, ''
    UNION ALL SELECT 0, 6666, 251251, 1, ''
    UNION ALL SELECT 1460, 0, 251604, 1, ''
    UNION ALL SELECT 1460, 0, 240194, 3, ''
    UNION ALL SELECT 1460, 0, 240211, 1, ''
    UNION ALL SELECT 1460, 0, 240535, 23, 'go_broken_shore_cage'
    UNION ALL SELECT 1460, 0, 248819, 2, 'go_broken_shore_cage'
    UNION ALL SELECT 1460, 0, 240214, 3, ''
    UNION ALL SELECT 1460, 0, 240215, 1, 'go_broken_shore_ashes'
    UNION ALL SELECT 1460, 0, 241523, 9, ''
    UNION ALL SELECT 1460, 0, 241535, 3, ''
    UNION ALL SELECT 1460, 0, 241536, 4, ''
    UNION ALL SELECT 1460, 0, 241537, 6, ''
    UNION ALL SELECT 1460, 0, 241538, 8, ''
    UNION ALL SELECT 0, 7053, 246274, 1, ''
    UNION ALL SELECT 0, 5553, 246706, 1, 'go_stormwind_legion_portal'
    UNION ALL SELECT 0, 5555, 246707, 1, 'go_stormwind_legion_portal'
    UNION ALL SELECT 0, 7000, 254292, 1, 'go_stormwind_portal_to_dalaran'
    UNION ALL SELECT 0, 5829, 246854, 1, 'go_dalaran_above_karazhan'
    UNION ALL SELECT 1220, 0, 246002, 1, ''
    UNION ALL SELECT 0, 7622, 257872, 1, 'go_ulduar_teleportation_pad'
    UNION ALL SELECT 1529, 0, 246020, 1, 'go_guardians_arcanum'
    UNION ALL SELECT 1529, 0, 249386, 1, ''
    UNION ALL SELECT 1529, 0, 253980, 1, 'go_notable_antiquities'
)
SELECT 'Object or script mismatch' AS problem, o.*
FROM objects o
WHERE o.qty <> (
    SELECT COUNT(*) FROM gameobject g JOIN gameobject_template t ON t.entry = g.id
    WHERE g.map = o.map_id AND g.PhaseId = o.phase_id AND g.id = o.entry AND t.ScriptName = o.script
);

-- The regular ferry and its crew yield the berth to the third fleet.
SELECT 'Northrend ferry' AS problem WHERE NOT EXISTS (
    SELECT 1 FROM transports WHERE entry = 190536 AND phaseUseFlags = 128 AND phaseId = 6821
)
UNION ALL SELECT 'Northrend ferry crew' WHERE (
    SELECT COUNT(DISTINCT id) FROM creature WHERE map = 614 AND id BETWEEN 31788 AND 31793
        AND phaseUseFlags = 128 AND phaseId = 6821
) <> 6
UNION ALL SELECT 'Stormwind dock staff' WHERE (
    SELECT COUNT(*) FROM creature WHERE map = 0 AND phaseUseFlags = 128 AND phaseId = 6821
        AND (guid, id) IN ((313520,29712),(313523,26548),(313526,29712))
) <> 3
UNION ALL SELECT 'Light-Infused Crystals' WHERE NOT EXISTS (
    SELECT 1 FROM gameobject_template g JOIN conditions c ON g.Data10 = c.SourceEntry
    WHERE g.entry = 251234 AND g.Data10 = 215598 AND c.SourceTypeOrReferenceId = 24
        AND c.ConditionTypeOrReference = 24 AND c.ConditionTarget = 1 AND c.ConditionValue1 = 3
        AND c.NegativeCondition = 0
)
UNION ALL SELECT 'Harbor weather' WHERE (
    SELECT COUNT(DISTINCT quest_start) FROM spell_area WHERE spell = 214608 AND area = 4411
        AND (quest_start, quest_start_status, quest_end, quest_end_status) IN
            ((40519,74,42782,1),(42782,74,42740,9),(43806,8,0,11)) AND flags & 3 = 3
) <> 3
UNION ALL SELECT 'Harbor weather after skipping' WHERE (
    SELECT COUNT(DISTINCT ConditionValue1) FROM conditions
    WHERE SourceTypeOrReferenceId = 17 AND SourceEntry = 214608 AND NegativeCondition = 1
        AND (ConditionTypeOrReference, ConditionValue1, ConditionValue2) IN
            ((8,44659,0),(47,44663,74),(47,43806,66))
) <> 3;

-- Missing WMO flags can crash a client that tries to load a ship or bridge.
WITH models (entry, display_id) AS
(
    SELECT 259041,12843 UNION ALL SELECT 251513,12843 UNION ALL
    SELECT 251604,18022 UNION ALL SELECT 240211,30511 UNION ALL
    SELECT 242549,36419 UNION ALL SELECT 254234,36419 UNION ALL
    SELECT 246274,9150 UNION ALL SELECT 246854,35175
)
SELECT 'Missing map object, WMO flag or transport settings' AS problem, m.entry, m.display_id
FROM models m
LEFT JOIN gameobject_template g ON g.entry = m.entry AND g.displayId = m.display_id
LEFT JOIN gameobject_template_addon a ON a.entry = m.entry AND (a.flags & 1048576) <> 0
WHERE g.entry IS NULL OR a.entry IS NULL
   OR (m.entry = 251513 AND (g.type <> 15 OR g.Data0 <> 5698 OR (a.flags & 40) <> 40));

-- Each crystal vehicle needs its own structure within the script's search range.
SELECT 'Crystal vehicle without matching structure' AS problem, c.guid
FROM creature c LEFT JOIN gameobject g ON g.map = c.map
    AND g.id = IF(c.ScriptName = 'npc_broken_shore_spire', 240194, 240214)
    AND POW(c.position_x - g.position_x, 2) + POW(c.position_y - g.position_y, 2)
        + POW(c.position_z - g.position_z, 2) <= 100
WHERE c.map = 1460 AND c.id = 109494
GROUP BY c.guid HAVING COUNT(g.guid) <> 1;

-- A full clear of the Black City must fill tree 42770 without respawns.
-- The spire vehicles each carry three crystals. The scripted rescue
-- near the entrance and the four gateway anchors belong to earlier events.
WITH city (points) AS
(
    SELECT CASE
        WHEN c.id IN (90506,90525,91970,94191,102696,102702,102706) THEN 1
        WHEN c.id IN (94189,97510,101667,110616,110617) THEN 2
        WHEN c.id = 109494 THEN 3
        WHEN c.id IN (94190,100621,102701,110615) THEN 5
        WHEN c.id IN (91967,102697,102698,102699,102703,102704,102705,110614) THEN 10
        ELSE 0 END
    FROM creature c
    WHERE c.map = 1460 AND c.position_x BETWEEN 900 AND 1400 AND c.position_y BETWEEN 2100 AND 2380
    UNION ALL
    SELECT 2 FROM gameobject WHERE map = 1460 AND id = 240535
)
SELECT 'Black City progress' AS problem, SUM(points) AS total
FROM city HAVING COALESCE(SUM(points), 0) < 300;

-- Only the first two groups need to die. The next five introduce the
-- Legion commanders and the eighth attacks the Horde on the ridge.
WITH waves (group_id, qty) AS
(
    SELECT 1, 31
    UNION ALL SELECT 2, 11
    UNION ALL SELECT 3, 8
    UNION ALL SELECT 4, 28
    UNION ALL SELECT 5, 16
    UNION ALL SELECT 6, 5
    UNION ALL SELECT 7, 7
    UNION ALL SELECT 8, 4
)
SELECT 'Tomb of Sargeras wave' AS problem, w.*
FROM waves w
WHERE w.qty <> (
    SELECT COUNT(*) FROM creature_summon_groups s JOIN creature_template t ON t.entry = s.entry
    WHERE s.summonerId = 1460 AND s.summonerType = 2 AND s.groupId = w.group_id
      AND (w.group_id > 2 OR t.ScriptName = 'npc_broken_shore_demon')
);

WITH destinations (spell, effect_index, map_id, x, y, z) AS
(
    SELECT 197107, 0, 0, -8493.3, 1073.8, 18.0
    UNION ALL SELECT 199358, 0, 1460, 441.2, 2023.8, 4.4
    UNION ALL SELECT 227791, 0, 1460, 817.7, 2171.4, 86.1
    UNION ALL SELECT 181546, 0, 1460, 1408.1, 2159.6, 21.5
    UNION ALL SELECT 208514, 0, 0, -8400.2, 1383.1, 135.1
    UNION ALL SELECT 228327, 0, 0, -11099.8, -2212.4, 757.8
    UNION ALL SELECT 227857, 1, 1220, -828.7, 4371.8, 738.6
    UNION ALL SELECT 225203, 0, 1220, -828.7, 4371.8, 738.6
    UNION ALL SELECT 121857, 0, 0, -8998.1, 861.3, 29.6
    UNION ALL SELECT 210240, 0, 1579, 1501, -24.4, 421
    UNION ALL SELECT 226766, 2, 0, -11123.3, -2014.4, 47.1
    UNION ALL SELECT 223838, 0, 1529, 1706.5, 2275.2, 49.8
    UNION ALL SELECT 224317, 0, 0, -11114.6, -1853.5, 761.2
    UNION ALL SELECT 228594, 0, 1220, -862.2, 4623.2, 749.6
)
SELECT 'Teleport destination' AS problem, d.*
FROM destinations d LEFT JOIN spell_target_position s ON s.ID = d.spell AND s.EffectIndex = d.effect_index
WHERE s.ID IS NULL OR s.MapID <> d.map_id
   OR ABS(s.PositionX - d.x) > 0.1 OR ABS(s.PositionY - d.y) > 0.1 OR ABS(s.PositionZ - d.z) > 0.1;

WITH scenes (scene_id, package_id, script) AS
(
    SELECT 1335, 1661, 'scene_legion_leave_stormwind'
    UNION ALL SELECT 1340, 1666, ''
    UNION ALL SELECT 1351, 1677, ''
    UNION ALL SELECT 1356, 1678, 'scene_broken_shore_cliff'
    UNION ALL SELECT 1373, 1691, 'scene_broken_shore_city'
    UNION ALL SELECT 1474, 1750, ''
    UNION ALL SELECT 1445, 1722, 'scene_demons_among_us'
    UNION ALL SELECT 1449, 1728, 'scene_dalaran_teleport'
    UNION ALL SELECT 1467, 1747, ''
    UNION ALL SELECT 1473, 1748, ''
)
SELECT 'Scene script or package' AS problem, x.*
FROM scenes x LEFT JOIN scene_template s ON s.SceneId = x.scene_id
WHERE s.SceneId IS NULL OR s.ScriptPackageID <> x.package_id OR s.ScriptName <> x.script;

WITH spells (spell, script) AS
(
    SELECT 221079, 'spell_broken_shore_fel_missile'
    UNION ALL SELECT 221081, 'spell_broken_shore_fel_missile'
    UNION ALL SELECT 225170, 'spell_broken_shore_fel_missile'
    UNION ALL SELECT 225172, 'spell_broken_shore_fel_missile'
    UNION ALL SELECT 200891, 'spell_fallen_lion_jace'
    UNION ALL SELECT 202552, 'spell_fallen_lion_listening'
    UNION ALL SELECT 180599, 'spell_elysiana_revisit_chapter'
    UNION ALL SELECT 180679, 'spell_elysiana_revisit_chapter'
    UNION ALL SELECT 180823, 'spell_elysiana_revisit_chapter'
    UNION ALL SELECT 227039, 'spell_neutralize_anomalous_energies'
    UNION ALL SELECT 227952, 'spell_legion_skip_introduction'
)
SELECT 'Missing spell script' AS problem, x.*
FROM spells x LEFT JOIN spell_script_names s ON s.spell_id = x.spell AND s.ScriptName = x.script
WHERE s.spell_id IS NULL;

SELECT 'Spire crystals' AS problem
WHERE (SELECT COUNT(DISTINCT seat_id) FROM vehicle_template_accessory
       WHERE entry = 109494 AND accessory_entry = 91704 AND seat_id BETWEEN 0 AND 2) <> 3
UNION ALL SELECT 'Command ship above the road to Varian'
WHERE NOT EXISTS (
    SELECT 1 FROM creature c JOIN creature_template t ON c.id = t.entry
    WHERE c.map = 1460 AND c.id = 101103 AND c.position_y > 2200 AND t.faction = 2780
)
UNION ALL SELECT 'Siege cannon'
WHERE NOT EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry = 100959 AND spell_id = 199980)
UNION ALL SELECT 'Flight to Stormwind Keep'
WHERE NOT EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry = 100696 AND spell_id = 200569)
UNION ALL SELECT 'Khadgar in the Citadel'
WHERE NOT EXISTS (SELECT 1 FROM conversation_template WHERE Id = 1006 AND ScriptName = 'conversation_khadgar_stairs')
UNION ALL SELECT 'Letter to Anduin'
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c JOIN creature_template t ON t.entry = c.ConditionValue2
    WHERE c.SourceTypeOrReferenceId = 13 AND c.SourceGroup = 2 AND c.SourceEntry = 197794
      AND c.ConditionTypeOrReference = 31 AND c.ConditionValue1 = 3 AND c.NegativeCondition = 0
      AND t.entry = 100429 AND t.faction = 1812
)
UNION ALL SELECT 'Defiled Consecration'
WHERE NOT EXISTS (
    SELECT 1 FROM spell_areatrigger s JOIN areatrigger_template t ON t.Id = s.AreaTriggerId
    JOIN areatrigger_template_actions a ON a.AreaTriggerId = t.Id
    WHERE s.SpellMiscId = 5856 AND t.Id = 10560 AND t.Type = 0 AND t.Data0 = 8
      AND a.ActionType = 0 AND a.ActionParam = 202704 AND a.TargetType = 2
)
UNION ALL SELECT 'Ulduar sentry'
WHERE NOT EXISTS (
    SELECT 1 FROM spell_areatrigger s JOIN areatrigger_template t ON t.Id = s.AreaTriggerId
    WHERE s.SpellMiscId = 6734 AND t.Id = 11286 AND t.ScriptName = 'at_ulduar_beaming_gaze'
)
UNION ALL SELECT 'Karazhan entrance'
WHERE NOT EXISTS (SELECT 1 FROM areatrigger_scripts WHERE entry = 4131 AND ScriptName = 'at_karazhan_hiding_in_the_stacks')
UNION ALL SELECT 'Notable Antiquities of Ancient Azeroth'
WHERE NOT EXISTS (
    SELECT 1 FROM gameobject_template g JOIN gameobject_loot_template l ON l.Entry = g.Data1
    WHERE g.entry = 253980 AND l.Item = 140635 AND l.QuestRequired = 1 AND l.Chance = 100
)
UNION ALL SELECT 'City Under Siege offer'
WHERE NOT EXISTS (SELECT 1 FROM quest_template_addon WHERE ID = 44182 AND ScriptName = 'q_dalaran_under_siege');
