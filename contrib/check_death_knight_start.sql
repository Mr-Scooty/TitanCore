-- Read-only checks for a Legion 7.3.5 world database after the Scarlet Enclave updates.
-- Every query should return zero rows. Negative starter and ender IDs denote gameobjects.
-- A race mask of zero here means all races. Targets are creature credits or quest items.
WITH route (quest_id, starter, ender, prev_id, next_id, quest_group, race_mask, targets) AS
(
    SELECT 12593, 25462, 28357, 0, 0, 0, 0, '' -- In Service Of The Lich King
    UNION ALL SELECT 12619, 28357, 28357, 12593, 0, 0, 0, '1:38631' -- The Emblazoned Runeblade
    UNION ALL SELECT 12842, 28357, 28357, 12619, 0, 0, 0, '' -- Runeforging: Preparation For Battle
    UNION ALL SELECT 12848, 28357, 28357, 12842, 0, 0, 0, '0:29519' -- The Endless Hunger
    UNION ALL SELECT 12636, 28357, 25462, 12848, 0, 0, 0, '' -- The Eye Of Acherus
    UNION ALL SELECT 12641, 25462, 25462, 12636, 0, 0, 0, '0:28525,0:28542,0:28543,0:28544' -- Death Comes From On High
    UNION ALL SELECT 12657, 25462, 28444, 12641, 0, 0, 0, '' -- The Might Of The Scourge
    UNION ALL SELECT 12850, 28444, 28510, 12657, 0, 0, 0, '' -- Report To Scourge Commander Thalanor
    UNION ALL SELECT 12849, 28472, 28472, 12657, 0, 0, 0, '' -- The Power Of Blood, Frost And Unholy
    UNION ALL SELECT 12670, 28510, 28377, 12850, 0, 0, 0, '' -- The Scarlet Harvest
    UNION ALL SELECT 12678, 28377, 28377, 12670, 12697, -12733, 0, '0:28763x10,0:28764x10' -- If Chaos Drives, Let Suffering Hold The Reins
    UNION ALL SELECT 12680, 28653, 28653, 12670, 0, 0, 0, '0:28767' -- Grand Theft Palomino
    UNION ALL SELECT 12733, 29047, 29047, 12670, 12697, -12733, 0, '0:29025x5' -- Death's Challenge
    UNION ALL SELECT 12679, 28647, 28647, 12670, 12697, -12733, 0, '1:39160x15' -- Tonight We Dine In Havenshire
    UNION ALL SELECT 12711, -190917, -190917, 12670, 0, 0, 0, '' -- Abandoned Mail
    UNION ALL SELECT 12687, 28653, 28653, 12680, 12697, -12733, 0, '' -- Into the Realm of Shadows
    UNION ALL SELECT 12697, 28377, 28658, 0, 0, 0, 0, '' -- Gothik the Harvester
    UNION ALL SELECT 12698, 28658, 28658, 12697, 0, 0, 0, '0:28845x5' -- The Gift That Keeps On Giving
    UNION ALL SELECT 12700, 28658, 28377, 12698, 0, 0, 0, '' -- An Attack Of Opportunity
    UNION ALL SELECT 12701, 28377, 28377, 12700, 0, 0, 0, '0:28849x100' -- Massacre At Light's Point
    UNION ALL SELECT 12706, 28377, 28444, 12701, 0, 0, 0, '1:39269' -- Victory At Death's Breach!
    UNION ALL SELECT 12714, 28444, 28907, 12706, 0, 0, 0, '' -- The Will Of The Lich King
    UNION ALL SELECT 12715, 28907, 28911, 12714, 0, 0, 0, '' -- The Crypt of Remembrance
    UNION ALL SELECT 12716, 28919, 28919, 12714, 0, 0, 0, '1:39324,1:39326,1:39328x10' -- The Plaguebringer's Request
    UNION ALL SELECT 12719, 28911, 28911, 12715, 0, 0, 0, '0:28945,1:39362' -- Nowhere To Run And Nowhere To Hide
    UNION ALL SELECT 12722, 28910, 28910, 12715, 0, 0, 0, '0:28984x10,0:28986x15' -- Lambs To The Slaughter
    UNION ALL SELECT 12717, 28919, -190936, 12716, 0, 0, 0, '1:39329' -- Noth's Special Brew
    UNION ALL SELECT 12718, -190936, -190936, 12717, 0, 0, 0, '1:39328x20' -- More Skulls For Brew
    UNION ALL SELECT 12720, 28911, 28911, 12719, 0, 0, 0, '' -- How To Win Friends And Influence Enemies
    UNION ALL SELECT 12723, 28911, 28914, 12720, 0, 0, 0, '' -- Behind Scarlet Lines
    UNION ALL SELECT 12724, 28914, 28914, 12723, 0, 0, 0, '1:39504' -- The Path Of The Righteous Crusader
    UNION ALL SELECT 12725, 28913, 28912, 12723, 0, 0, 0, '' -- Brothers In Death
    UNION ALL SELECT 12727, 28912, 28913, 12725, 0, 0, 0, '1:39510' -- Bloody Breakout
    UNION ALL SELECT 12738, 28913, 29053, 12727, 0, 0, 0, '' -- A Cry For Vengeance!
    UNION ALL SELECT 12742, 29053, 29053, 12738, 12751, 12739, 1, '0:29061' -- A Special Surprise (Human)
    UNION ALL SELECT 12743, 29053, 29053, 12738, 12751, 12739, 8, '0:29065' -- A Special Surprise (Night Elf)
    UNION ALL SELECT 12744, 29053, 29053, 12738, 12751, 12739, 4, '0:29067' -- A Special Surprise (Dwarf)
    UNION ALL SELECT 12745, 29053, 29053, 12738, 12751, 12739, 64, '0:29068' -- A Special Surprise (Gnome)
    UNION ALL SELECT 12746, 29053, 29053, 12738, 12751, 12739, 1024, '0:29070' -- A Special Surprise (Draenei)
    UNION ALL SELECT 28649, 29053, 29053, 12738, 12751, 12739, 2097152, '0:49355' -- A Special Surprise (Worgen)
    UNION ALL SELECT 12739, 29053, 29053, 12738, 12751, 12739, 32, '0:29032' -- A Special Surprise (Tauren)
    UNION ALL SELECT 12747, 29053, 29053, 12738, 12751, 12739, 512, '0:29074' -- A Special Surprise (Blood Elf)
    UNION ALL SELECT 12748, 29053, 29053, 12738, 12751, 12739, 2, '0:29072' -- A Special Surprise (Orc)
    UNION ALL SELECT 12749, 29053, 29053, 12738, 12751, 12739, 128, '0:29073' -- A Special Surprise (Troll)
    UNION ALL SELECT 12750, 29053, 29053, 12738, 12751, 12739, 16, '0:29071' -- A Special Surprise (Undead)
    UNION ALL SELECT 28650, 29053, 29053, 12738, 12751, 12739, 256, '0:49356' -- A Special Surprise (Goblin)
    UNION ALL SELECT 12751, 29053, 28913, 0, 0, 0, 0, '' -- A Sort Of Homecoming
    UNION ALL SELECT 12754, 28914, 28914, 12751, 0, 0, 0, '1:39646,1:39647' -- Ambush At The Overlook
    UNION ALL SELECT 12755, 28914, 29077, 12754, 0, 0, 0, '1:39647' -- A Meeting With Fate
    UNION ALL SELECT 12756, 29077, 28914, 12755, 0, 0, 0, '1:39654' -- The Scarlet Onslaught Emerges
    UNION ALL SELECT 12757, 28914, 28444, 12756, 0, 0, 0, '1:39654' -- Scarlet Armies Approach...
    UNION ALL SELECT 12778, 28444, 29110, 12757, 0, 0, 0, '' -- The Scarlet Apocalypse
    UNION ALL SELECT 12779, 29110, 29110, 12778, 0, 0, 0, '0:29104x10,0:29150x150' -- An End To All Things...
    UNION ALL SELECT 12800, 29110, 31082, 12779, 0, 0, 0, '' -- The Lich King's Command
    UNION ALL SELECT 12801, 31082, 29173, 12800, 0, 0, 0, '0:29245' -- The Light of Dawn
    UNION ALL SELECT 13165, 29173, 31084, 12801, 0, 0, 0, '' -- Taking Back Acherus
    UNION ALL SELECT 13166, 31084, 31084, 13165, 0, 0, 0, '0:31099,0:31100x10' -- The Battle For The Ebon Hold
    UNION ALL SELECT 13188, 31084, 107574, 13166, 0, 0, 824181837, '1:43440' -- Where Kings Walk
    UNION ALL SELECT 13189, 31084, 14720, 13166, 0, 0, 234881970, '1:43441' -- Saurfang's Blessing
),
items (quest_id, item_id) AS
(
    SELECT 12848, 40732
    UNION ALL SELECT 12698, 39253
    UNION ALL SELECT 12706, 39269
    UNION ALL SELECT 12717, 39329
    UNION ALL SELECT 12720, 39418
    UNION ALL SELECT 12754, 39645
    UNION ALL SELECT 12755, 39647
    UNION ALL SELECT 12756, 39654
    UNION ALL SELECT 12757, 39654
    UNION ALL SELECT 12779, 39700
    UNION ALL SELECT 13188, 43440
    UNION ALL SELECT 13189, 43441
),
checks AS
(
    SELECT r.quest_id, t.LogTitle,
        CASE
            WHEN t.ID IS NULL OR t.QuestSortID<>-372 THEN 'missing class quest'
            WHEN a.ID IS NULL THEN 'missing addon'
            WHEN EXISTS (SELECT 1 FROM disables WHERE sourceType=1 AND entry=r.quest_id) THEN 'disabled quest'
            WHEN a.AllowableClasses<>32 OR t.AllowableRaces<>IF(r.race_mask=0,~0,r.race_mask) THEN 'class or race eligibility'
            WHEN r.prev_id<>a.PrevQuestID OR r.next_id<>a.NextQuestID OR r.quest_group<>a.ExclusiveGroup THEN 'quest order'
            WHEN COALESCE((SELECT GROUP_CONCAT(id ORDER BY id) FROM creature_queststarter WHERE quest=r.quest_id),'')
                    <>CASE WHEN r.quest_id=13165 THEN '29173,31084' WHEN r.starter>0 THEN r.starter ELSE '' END
              OR COALESCE((SELECT GROUP_CONCAT(id) FROM gameobject_queststarter WHERE quest=r.quest_id),'')<>IF(r.starter<0,-r.starter,'') THEN 'starter'
            WHEN COALESCE((SELECT GROUP_CONCAT(id) FROM creature_questender WHERE quest=r.quest_id),'')<>IF(r.ender>0,r.ender,'')
              OR COALESCE((SELECT GROUP_CONCAT(id) FROM gameobject_questender WHERE quest=r.quest_id),'')<>IF(r.ender<0,-r.ender,'') THEN 'ender'
            WHEN NOT EXISTS (
                SELECT 1 FROM quest_poi b JOIN quest_poi_points p ON p.QuestID=b.QuestID AND p.Idx1=b.Idx1
                WHERE b.QuestID=r.quest_id AND b.ObjectiveIndex=-1
                  AND b.MapID=CASE WHEN r.quest_id=13189 THEN 1 WHEN r.quest_id>=13165 AND r.quest_id<=13188 THEN 0 ELSE 609 END
            ) THEN 'missing turn-in marker'
            WHEN r.quest_id=12801 AND NOT EXISTS (
                SELECT 1 FROM quest_poi_points p JOIN script_waypoint w ON w.entry=29173 AND w.pointid=9
                WHERE p.QuestID=12801 AND p.Idx1=0 AND POW(w.location_x-p.X,2)+POW(w.location_y-p.Y,2)<=25
            ) THEN 'turn-in marker away from Darion'
            WHEN COALESCE((SELECT GROUP_CONCAT(CONCAT(o.Type,':',o.ObjectID,IF(o.Amount>1,CONCAT('x',o.Amount),'')) ORDER BY o.Type,o.ObjectID)
                           FROM quest_objectives o WHERE o.QuestID=r.quest_id),'')<>r.targets THEN 'objectives'
            WHEN t.ID IN (12842,12687,12720) AND (a.SpecialFlags & 66)<>66 THEN 'scripted event'
            WHEN t.StartItem<>COALESCE(i.item_id,0) THEN 'missing or unexpected item on accept'
            WHEN t.ID=12718 AND (a.SpecialFlags & 1)=0 THEN 'repeatable turn-in'
            WHEN t.ID=12755 AND a.SourceSpellID<>53081 THEN 'disguise'
            WHEN (t.ID=12619 AND t.RewardSpell<>53431) OR (t.ID=12687 AND t.RewardSpell<>52382)
              OR (t.ID=12801 AND t.RewardSpell<>53821) THEN 'reward spell'
            WHEN r.quest_group=12739 AND NOT EXISTS (
                SELECT 1 FROM quest_objectives o JOIN creature c ON c.id=o.ObjectID JOIN creature_template ct ON ct.entry=c.id
                WHERE o.QuestID=r.quest_id AND c.map=609 AND c.PhaseId=171 AND ct.ScriptName='npc_a_special_surprise'
            ) THEN 'prisoner missing or in wrong phase'
        END AS issue
    FROM route r
    LEFT JOIN items i ON i.quest_id=r.quest_id
    LEFT JOIN quest_template t ON t.ID=r.quest_id
    LEFT JOIN quest_template_addon a ON a.ID=r.quest_id
)
SELECT quest_id, LogTitle, issue FROM checks WHERE issue IS NOT NULL ORDER BY quest_id;

-- New Avalon branches join at the crypt and the inn.
WITH prerequisites (quest_id, required_reward) AS
(
    SELECT 12723, 12716
    UNION ALL SELECT 12723, 12722
    UNION ALL SELECT 12754, 12724
)
SELECT p.* FROM prerequisites p WHERE NOT EXISTS (
    SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId=19 AND c.SourceGroup=0 AND c.SourceEntry=p.quest_id
    AND c.ElseGroup=0 AND c.ConditionTypeOrReference=8 AND c.ConditionValue1=p.required_reward AND c.NegativeCondition=0
);

-- Include summoned creatures, which do not have static spawns.
WITH bindings (entry, script) AS
(
    SELECT 28511, 'npc_eye_of_acherus'
    UNION ALL SELECT 28534, 'npc_valkyr_battle_maiden'
    UNION ALL SELECT 28406, 'npc_death_knight_initiate'
    UNION ALL SELECT 29521, 'npc_unworthy_initiate_anchor'
    UNION ALL SELECT 29519, 'npc_unworthy_initiate'
    UNION ALL SELECT 29520, 'npc_unworthy_initiate'
    UNION ALL SELECT 29565, 'npc_unworthy_initiate'
    UNION ALL SELECT 29566, 'npc_unworthy_initiate'
    UNION ALL SELECT 29567, 'npc_unworthy_initiate'
    UNION ALL SELECT 28653, 'npc_salanar_the_horseman'
    UNION ALL SELECT 28768, 'npc_ros_dark_rider'
    UNION ALL SELECT 28782, 'npc_acherus_deathcharger'
    UNION ALL SELECT 28788, 'npc_salanar_the_horseman'
    UNION ALL SELECT 28658, 'npc_dkc1_gothik'
    UNION ALL SELECT 28845, 'npc_scarlet_ghoul'
    UNION ALL SELECT 28817, 'npc_scarlet_miner_cart'
    UNION ALL SELECT 28841, 'npc_scarlet_miner'
    UNION ALL SELECT 28833, 'npc_lights_point_cannon'
    UNION ALL SELECT 28610, 'npc_crusade_persuaded'
    UNION ALL SELECT 28939, 'npc_crusade_persuaded'
    UNION ALL SELECT 28940, 'npc_crusade_persuaded'
    UNION ALL SELECT 28912, 'npc_koltira_deathweaver'
    UNION ALL SELECT 29001, 'npc_high_inquisitor_valroth'
    UNION ALL SELECT 29076, 'npc_scarlet_courier'
    UNION ALL SELECT 29173, 'npc_highlord_darion_mograine'
    UNION ALL SELECT 29175, 'npc_the_lich_king_tirion_dawn'
    UNION ALL SELECT 29183, 'npc_the_lich_king_tirion_dawn'
    UNION ALL SELECT 31094, 'npc_acherus_defender'
    UNION ALL SELECT 107574, 'npc_ebon_blade_reception'
    UNION ALL SELECT 14720, 'npc_ebon_blade_reception'
)
SELECT b.entry, b.script AS expected_script FROM bindings b
LEFT JOIN creature_template t ON t.entry=b.entry WHERE t.entry IS NULL OR t.ScriptName<>b.script;

-- All twelve buttons use lock 1796 and the key supplied by The Endless Hunger.
SELECT 'Acherus Soul Prison' AS issue
WHERE (SELECT COUNT(DISTINCT g.id) FROM gameobject g JOIN gameobject_template t ON t.entry=g.id
       WHERE g.map=609 AND (g.id=191577 OR g.id BETWEEN 191580 AND 191590)
         AND t.type=1 AND t.Data1=1796 AND t.ScriptName='go_acherus_soul_prison')<>12
   OR (SELECT COUNT(*) FROM creature WHERE map=609 AND id=29521)<>12;

-- The Eye needs both the four survey targets and the surrounding defenders.
SELECT 'Death Comes From On High' AS issue
WHERE (SELECT COUNT(DISTINCT id) FROM creature WHERE map=609 AND PhaseId=170
       AND id IN (28525,28542,28543,28544))<>4
   OR (SELECT COUNT(DISTINCT ConditionValue2) FROM conditions WHERE SourceTypeOrReferenceId=13
       AND SourceGroup=1 AND SourceEntry=51859 AND ConditionTypeOrReference=31 AND ConditionValue1=3
       AND ConditionValue2 IN (28525,28542,28543,28544))<>4
   OR (SELECT COUNT(*) FROM creature WHERE map=609 AND PhaseGroup=371 AND id=28529)<108
   OR (SELECT COUNT(DISTINCT id) FROM creature WHERE map=609 AND PhaseGroup=371
       AND id IN (28530,28548,28558,28559,28560,28594))<>6;

-- These actions must be on the possessed creature's bar for client casts.
WITH buttons (entry, slot1, slot2, slot3, slot5) AS
(
    SELECT 28511, 51859, 51904, 52006, 52694
    UNION ALL SELECT 28605, 52264, 52268, 0, 0
    UNION ALL SELECT 28606, 52264, 52268, 0, 0
    UNION ALL SELECT 28607, 52264, 52268, 0, 0
    UNION ALL SELECT 28782, 52362, 0, 0, 0
    UNION ALL SELECT 28833, 52435, 52576, 0, 52588
    UNION ALL SELECT 28670, 53114, 53112, 53110, 0
)
SELECT b.* FROM buttons b LEFT JOIN creature_template t ON t.entry=b.entry
WHERE t.entry IS NULL OR t.spell1<>b.slot1 OR t.spell2<>b.slot2 OR t.spell3<>b.slot3 OR t.spell5<>b.slot5;

WITH bindings (spell_id, script) AS
(
    SELECT 51769, 'spell_q12619_emblazon_runeblade'
    UNION ALL SELECT 51770, 'spell_q12619_emblazon_runeblade_effect'
    UNION ALL SELECT 51858, 'spell_q12641_death_comes_from_on_high'
    UNION ALL SELECT 52375, 'spell_acherus_initiate_death_coil'
    UNION ALL SELECT 52694, 'spell_q12641_recall_eye_of_acherus'
    UNION ALL SELECT 52751, 'spell_dk_death_gate'
)
SELECT b.spell_id, b.script AS expected_script FROM bindings b WHERE NOT EXISTS (
    SELECT 1 FROM spell_script_names s WHERE s.spell_id=b.spell_id AND s.ScriptName=b.script
);

SELECT 'Undying Resolve death proc and cooldown' AS issue
WHERE NOT EXISTS (SELECT 1 FROM spell_proc WHERE SpellId=51915 AND (ProcFlags & 16777216)<>0 AND Cooldown=600000)
UNION ALL SELECT 'Scourgestone removed from the starting outfit'
WHERE EXISTS (SELECT 1 FROM playercreateinfo_item WHERE class IN (0,6) AND itemid=40582 AND amount=-1)
UNION ALL SELECT 'Scourgestone still usable after The Light of Dawn'
WHERE NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=54403
                  AND ConditionTypeOrReference=8 AND ConditionValue1=12801 AND NegativeCondition=1)
UNION ALL SELECT 'Acherus binding on learning Death Gate'
WHERE NOT EXISTS (SELECT 1 FROM spell_target_position WHERE ID=53821 AND EffectIndex=1 AND MapID=0);

-- Check aura transitions, including both racial branches in the final chapter.
WITH transitions (spell, area, start_id, start_status, end_id, races) AS
(
    SELECT 52693, 4298, 12687, 8, 12687, 0
    UNION ALL SELECT 52597, 4298, 12706, 64, 12757, 0
    UNION ALL SELECT 53081, 4298, 12755, 74, 12756, 0
    UNION ALL SELECT 53107, 4298, 12757, 64, 12779, 0
    UNION ALL SELECT 53405, 4298, 12779, 64, 0, 0
    UNION ALL SELECT 58354, 4281, 12801, 64, 13188, 2098253
    UNION ALL SELECT 58354, 4281, 12801, 64, 13189, 946
    UNION ALL SELECT 58361, 4281, 13166, 74, 13166, 0
    UNION ALL SELECT 58530, 12, 13165, 64, 13188, 2098253
    UNION ALL SELECT 58530, 1519, 13165, 64, 13188, 2098253
    UNION ALL SELECT 58551, 14, 13165, 64, 13189, 946
    UNION ALL SELECT 58551, 1637, 13165, 64, 13189, 946
)
SELECT t.* FROM transitions t WHERE NOT EXISTS (
    SELECT 1 FROM spell_area a WHERE a.spell=t.spell AND a.area=t.area AND a.quest_start=t.start_id
    AND a.quest_start_status=t.start_status AND a.quest_end=t.end_id AND a.quest_end_status=11
    AND a.racemask=t.races AND (a.flags & 3)=3
);

SELECT spell AS unexpected_global_silence FROM spell_area WHERE spell IN (58530,58551) AND area=0;

WITH destinations (portal, map_id, leader, reaction, quest_id, map_area) AS
(
    SELECT 58421, 0, 107574, 58533, 13188, 301
    UNION ALL SELECT 58419, 1, 14720, 58552, 13189, 321
)
SELECT d.* FROM destinations d
WHERE NOT EXISTS (SELECT 1 FROM spell_target_position WHERE ID=d.portal AND EffectIndex=0 AND MapID=d.map_id)
   OR NOT EXISTS (
       SELECT 1 FROM quest_poi b JOIN quest_poi_points p ON p.QuestID=b.QuestID AND p.Idx1=b.Idx1
       JOIN creature c ON c.map=b.MapID
       WHERE b.QuestID=d.quest_id AND b.ObjectiveIndex=-1 AND b.MapID=d.map_id AND b.WorldMapAreaId=d.map_area
         AND c.id=d.leader AND (c.id<>14720 OR c.PhaseId=177)
         AND POW(c.position_x-p.X,2)+POW(c.position_y-p.Y,2)<=25
   )
   OR NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=d.reaction AND ScriptName='spell_dk_capital_reaction');
