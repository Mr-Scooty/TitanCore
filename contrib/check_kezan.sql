-- Read-only checks for the Kezan route. Run on the updated world database.
-- Every result should be empty. A zero starter or ender indicates a remote handoff.
-- Objectives list type, object ID and amount in storage order.
WITH route (quest_id, starter, ender, previous_id, next_id, exclusive_group, objectives) AS
(
    SELECT 14138, 34668, 34872, 0, 0, 0, '1:60203:1' -- Taking Care of Business
    UNION ALL SELECT 14075, 34872, 34872, 14138, 25473, -14069, '0:34865:6' -- Trouble in the Mines
    UNION ALL SELECT 14069, 34872, 34872, 14138, 25473, -14069, '0:34830:8' -- Good Help is Hard to Find
    UNION ALL SELECT 25473, 34872, 34668, 0, 0, 0, '1:54453:1' -- Kaja'Cola
    UNION ALL SELECT 28349, 34668, 34874, 25473, 0, 0, '' -- Megs in Marketing
    UNION ALL SELECT 14071, 34874, 34874, 28349, 0, 0, '0:48323:1,0:34959:1,0:34957:1,0:34958:1' -- Rolling with my Homies
    UNION ALL SELECT 24567, 34874, 37106, 14071, 0, 0, '' -- Report for Tryouts
    UNION ALL SELECT 26712, 35053, 35120, 0, 0, 0, '' -- Off to the Bank
    UNION ALL SELECT 26711, 35054, 35120, 0, 0, 0, '' -- Off to the Bank
    UNION ALL SELECT 14070, 34668, 34668, 14071, 0, 0, '0:34835:1,0:34876:1,0:34877:1,0:34878:1' -- Do it Yourself
    UNION ALL SELECT 24488, 37106, 37106, 24567, 0, 0, '1:49752:6' -- The Replacements
    UNION ALL SELECT 14109, 35120, 35053, 26712, 0, 0, '1:47045:1,1:47046:1,1:47047:1' -- The New You
    UNION ALL SELECT 14110, 35120, 35054, 26711, 0, 0, '1:47045:1,1:47046:1,1:47047:1' -- The New You
    UNION ALL SELECT 24502, 37106, 0, 24488, 0, 0, '0:48271:1,0:37114:8' -- Necessary Roughness
    UNION ALL SELECT 24503, 0, 37106, 24502, 24520, 24503, '0:37203:1' -- Fourth and Goal
    UNION ALL SELECT 28414, 37106, 37106, 24502, 24520, 24503, '0:37203:1' -- Fourth and Goal
    UNION ALL SELECT 24520, 37106, 34668, 0, 0, 0, '' -- Give Sassy the News
    UNION ALL SELECT 14113, 35053, 34668, 0, 14115, 14113, '0:35175:10' -- Life of the Party
    UNION ALL SELECT 14153, 35054, 34668, 0, 14115, 14113, '0:35175:10' -- Life of the Party
    UNION ALL SELECT 14115, 34668, 34668, 0, 0, 0, '0:35200:12' -- Pirate Party Crashers
    UNION ALL SELECT 14116, 34668, 35222, 14115, 0, 0, '' -- The Uninvited Guest
    UNION ALL SELECT 14120, 35222, 34668, 14116, 0, 0, '' -- A Bazillion Macaroons?!
    UNION ALL SELECT 14122, 34668, 34668, 14120, 14125, -14124, '0:35486:1,1:46858:1' -- The Great Bank Heist
    UNION ALL SELECT 14121, 34874, 34874, 14120, 14125, -14124, '1:47530:12' -- Robbing Hoods
    UNION ALL SELECT 14123, 34693, 34693, 14120, 14125, -14124, '1:48937:1,1:48939:1,1:48941:1' -- Waltz Right In
    UNION ALL SELECT 14124, 34872, 34872, 14120, 14125, -14124, '1:48766:12' -- Liberate the Kaja'mite
    UNION ALL SELECT 14125, 34668, 37602, 0, 14126, 0, '2:201735:1,2:201733:1,2:201734:1,0:37598:1' -- 447
    UNION ALL SELECT 14126, 34668, 35222, 14125, 0, 0, '1:49866:1' -- Life Savings
)
SELECT r.quest_id, q.LogTitle
FROM route r
LEFT JOIN quest_template q ON q.ID = r.quest_id
LEFT JOIN quest_template_addon a ON a.ID = r.quest_id
WHERE q.ID IS NULL OR q.QuestSortID <> 4737
   OR COALESCE(a.PrevQuestID,0) <> r.previous_id OR COALESCE(a.NextQuestID,0) <> r.next_id
   OR COALESCE(a.ExclusiveGroup,0) <> r.exclusive_group
   OR COALESCE((SELECT GROUP_CONCAT(s.id) FROM creature_queststarter s WHERE s.quest = r.quest_id),'0') <> CAST(r.starter AS CHAR)
   OR COALESCE((SELECT GROUP_CONCAT(e.id) FROM creature_questender e WHERE e.quest = r.quest_id),'0') <> CAST(r.ender AS CHAR)
   OR COALESCE((SELECT GROUP_CONCAT(CONCAT(o.Type,':',o.ObjectID,':',o.Amount) ORDER BY o.StorageIndex)
                FROM quest_objectives o WHERE o.QuestID = r.quest_id),'') <> r.objectives;

-- Critical spawn locations. Multiple copies of each NPC can exist on this map.
WITH spawns (entry, phase, x, y, z) AS
(
    SELECT 34668,169,-8424,1366,105
    UNION ALL SELECT 34872,169,-8402,1315,102
    UNION ALL SELECT 34874,169,-8419,1342,103
    UNION ALL SELECT 37106,169,-8250,1470,43
    UNION ALL SELECT 48526,169,-8251,1484,41
    UNION ALL SELECT 37203,169,-8385,1482,127
    UNION ALL SELECT 34668,380,-8424,1366,105
    UNION ALL SELECT 34668,381,-8424,1366,105
    UNION ALL SELECT 35222,381,-8423,1348,115
    UNION ALL SELECT 34668,382,-8425,1322,103
    UNION ALL SELECT 34668,383,-8425,1322,103
    UNION ALL SELECT 34874,383,-8435,1317,103
    UNION ALL SELECT 34693,383,-8425,1329,102
    UNION ALL SELECT 34872,383,-8432,1277,104
    UNION ALL SELECT 34668,384,-8425,1322,103
    UNION ALL SELECT 37602,384,-8420,1323,105
    UNION ALL SELECT 35222,384,-7855,1847,7
    UNION ALL SELECT 36608,170,536,3272,0
    UNION ALL SELECT 36600,170,535,3271,0
)
SELECT s.* FROM spawns s
WHERE NOT EXISTS (SELECT 1 FROM creature c WHERE c.id=s.entry AND c.map=648 AND c.PhaseId=s.phase
                  AND ABS(c.position_x-s.x)<3 AND ABS(c.position_y-s.y)<3 AND ABS(c.position_z-s.z)<3);

WITH vehicles (entry, kit, script) AS
(
    SELECT 34840,448,'npc_kezan_hot_rod'
    UNION ALL SELECT 37179,579,'npc_kezan_buccaneer'
    UNION ALL SELECT 37213,582,'npc_kezan_buccaneer'
    UNION ALL SELECT 35486,476,'npc_kezan_vault'
    UNION ALL SELECT 37676,448,'npc_kezan_sassys_hot_rod'
)
SELECT v.* FROM vehicles v LEFT JOIN creature_template t ON t.entry=v.entry
WHERE t.entry IS NULL OR t.VehicleId<>v.kit OR t.ScriptName<>v.script OR t.AIName<>'';

WITH phases (phase, num_conditions) AS
(
    SELECT 379,2 UNION ALL SELECT 380,4 UNION ALL SELECT 381,2
    UNION ALL SELECT 382,1 UNION ALL SELECT 383,2 UNION ALL SELECT 384,1
)
SELECT p.* FROM phases p
WHERE NOT EXISTS (SELECT 1 FROM phase_area a WHERE a.AreaId=4737 AND a.PhaseId=p.phase)
   OR (SELECT COUNT(*) FROM conditions c WHERE c.SourceTypeOrReferenceId=26 AND c.SourceGroup=p.phase
       AND c.SourceEntry=4737 AND c.ConditionTypeOrReference=47) <> p.num_conditions;

-- Objects must be present in the phase where the player needs them.
WITH objects (entry, phase, script) AS
(
    SELECT 201603,169,''
    UNION ALL SELECT 195449,383,'go_kezan_vault'
    UNION ALL SELECT 195488,383,''
    UNION ALL SELECT 195515,383,''
    UNION ALL SELECT 195516,383,''
    UNION ALL SELECT 195518,383,''
    UNION ALL SELECT 201735,384,''
    UNION ALL SELECT 201733,384,''
    UNION ALL SELECT 201734,384,''
    UNION ALL SELECT 201736,384,'go_kezan_gasbot_panel'
    UNION ALL SELECT 201791,384,'go_kezan_yacht'
    UNION ALL SELECT 207355,384,'go_kezan_yacht'
)
SELECT o.* FROM objects o
WHERE NOT EXISTS (SELECT 1 FROM gameobject g JOIN gameobject_template t ON t.entry=g.id
                  WHERE g.id=o.entry AND g.map=648 AND g.PhaseId=o.phase AND t.ScriptName=o.script);

WITH menu (npc, menu_id, action_type, action_param) AS
(
    SELECT 34874,10595,56,46856
    UNION ALL SELECT 35126,10620,85,66780
    UNION ALL SELECT 35128,10622,85,66781
    UNION ALL SELECT 35130,10624,85,66782
    UNION ALL SELECT 34668,10547,85,70321
)
SELECT m.* FROM menu m
WHERE NOT EXISTS (SELECT 1 FROM gossip_menu_option o WHERE o.MenuId=m.menu_id AND o.OptionIndex=0
                  AND o.OptionType=1 AND o.OptionNpcFlag=1)
   OR NOT EXISTS (SELECT 1 FROM smart_scripts s WHERE s.entryorguid=m.npc AND s.source_type=0 AND s.event_type=62
                  AND s.event_param1=m.menu_id AND s.event_param2=0 AND s.action_type=m.action_type
                  AND s.action_param1=m.action_param);

WITH spells (spell_id, script) AS
(
    SELECT 66393,'spell_kezan_hot_rod'
    UNION ALL SELECT 70321,'spell_kezan_hot_rod'
    UNION ALL SELECT 66909,'spell_kezan_party_favor'
    UNION ALL SELECT 66910,'spell_kezan_party_favor'
    UNION ALL SELECT 66911,'spell_kezan_party_favor'
    UNION ALL SELECT 66912,'spell_kezan_party_favor'
    UNION ALL SELECT 66913,'spell_kezan_party_favor'
    UNION ALL SELECT 67682,'spell_kezan_kablooey_bombs'
)
SELECT s.* FROM spells s
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names n WHERE n.spell_id=s.spell_id AND n.ScriptName=s.script);

-- Kezan and the Lost Isles share map 648. Check the whole Kezan landmass,
-- including older spawns whose zoneId is zero.
SELECT DISTINCT c.id AS missing_creature_or_ai
FROM creature c LEFT JOIN creature_template t ON t.entry=c.id
WHERE c.map=648 AND c.position_x < -7200 AND
      (t.entry IS NULL OR (t.AIName='SmartAI' AND NOT EXISTS
       (SELECT 1 FROM smart_scripts s WHERE s.source_type=0 AND s.entryorguid=c.id) AND NOT EXISTS
       (SELECT 1 FROM smart_scripts s WHERE s.source_type=0 AND s.entryorguid=-CAST(c.guid AS SIGNED))));

SELECT DISTINCT g.id AS missing_gameobject
FROM gameobject g LEFT JOIN gameobject_template t ON t.entry=g.id
WHERE g.map=648 AND g.position_x < -7200 AND t.entry IS NULL;

-- The shipwreck needs a separate area phase and a visible first contact.
SELECT 'Life Savings handoff' AS missing_link
WHERE NOT EXISTS (SELECT 1 FROM phase_area WHERE AreaId=4721 AND PhaseId=170)
   OR NOT EXISTS (SELECT 1 FROM creature_queststarter WHERE id=36608 AND quest=14239)
   OR NOT EXISTS (SELECT 1 FROM creature_questender WHERE id=36608 AND quest=14239)
   OR NOT EXISTS (SELECT 1 FROM spell_area WHERE area=4721 AND spell=49416 AND quest_start=14126 AND quest_end=14239)
   OR (SELECT COUNT(*) FROM spell_target_position WHERE ID=74100 AND MapID=648 AND EffectIndex IN (0,1))<>2;
