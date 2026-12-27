-- Read-only verification for the 7.3.5 Pandaren start on TDB 735.00.
-- Run against the world database. Each query should return zero rows.
-- Targets use Type:ObjectID and an optional xAmount from quest_objectives.
-- The route follows the 7.3.5 WoWPro neutral guide. Empty NPC lists are
-- intentional for the pillar pickup (29782) and remote turn-in (29678).
WITH route (quest_id, starters, enders, prev_id, next_id, quest_group, class_mask, source_spell, quest_script, targets) AS
(
    SELECT 30027, '53566', '53566', 0, 29406, 0, 512, 0, '', '0:54139,0:57849' -- The Lesson of the Iron Bough
    UNION ALL SELECT 30033, '53566', '53566', 0, 29406, 0, 128, 0, '', '0:54139,0:57849' -- The Lesson of the Iron Bough
    UNION ALL SELECT 30034, '53566', '53566', 0, 29406, 0, 4, 0, '', '0:54139' -- The Lesson of the Iron Bough
    UNION ALL SELECT 30035, '53566', '53566', 0, 29406, 0, 16, 0, '', '0:54139,0:57849' -- The Lesson of the Iron Bough
    UNION ALL SELECT 30036, '53566', '53566', 0, 29406, 0, 8, 0, '', '0:54139,0:57849' -- The Lesson of the Iron Bough
    UNION ALL SELECT 30037, '53566', '53566', 0, 29406, 0, 64, 0, '', '0:54139,0:57849' -- The Lesson of the Iron Bough
    UNION ALL SELECT 30038, '53566', '53566', 0, 29406, 0, 1, 0, '', '0:54139' -- The Lesson of the Iron Bough
    UNION ALL SELECT 29406, '53566', '53566', 0, 0, 0, 0, 0, '', '0:53714x5' -- The Lesson of the Sandy Fist
    UNION ALL SELECT 29524, '53566', '53566', 29406, 0, 0, 0, 0, '', '0:54586x6' -- The Lesson of Stifled Pride
    UNION ALL SELECT 29408, '53566', '53566', 29524, 0, 0, 0, 0, '', '0:59570,0:59591' -- The Lesson of the Burning Scroll
    UNION ALL SELECT 29409, '53566', '53566', 29408, 0, 0, 0, 0, '', '0:54611' -- The Disciple's Challenge
    UNION ALL SELECT 29410, '53566', '54943', 29409, 0, 0, 0, 0, '', '' -- Aysa of the Tushui
    UNION ALL SELECT 29424, '54943', '54943', 29410, 29414, -29424, 0, 0, '', '1:72071x6' -- Items of Utmost Importance
    UNION ALL SELECT 29419, '54943', '54943', 29410, 29414, -29424, 0, 0, '', '0:54855' -- The Missing Driver
    UNION ALL SELECT 29414, '54567', '54608,54784', 0, 0, 0, 0, 0, 'q_the_way_of_the_tushui', '0:54856' -- The Way of the Tushui
    UNION ALL SELECT 29522, '54608', '54568', 29414, 0, 0, 0, 0, '', '' -- Ji of the Huojin
    UNION ALL SELECT 29417, '54568', '54568', 29522, 0, 0, 0, 0, '', '0:54131x8' -- The Way of the Huojin
    UNION ALL SELECT 29523, '54568', '54568', 29417, 29420, -29418, 0, 0, '', '1:72112' -- Fanning the Flames
    UNION ALL SELECT 29418, '54568', '54568', 29417, 29420, -29418, 0, 0, '', '1:72111x5' -- Kindling the Fire
    UNION ALL SELECT 29420, '54609', '54135', 0, 0, 0, 0, 0, '', '' -- The Spirit's Guardian
    UNION ALL SELECT 29664, '54135', '54135', 29420, 0, 0, 0, 0, '', '0:56037,0:56038,0:56040,0:56048' -- The Challenger's Fires
    UNION ALL SELECT 29421, '54135', '54135', 29664, 0, 0, 0, 0, 'q_only_the_worthy_shall_pass', '0:54734' -- Only the Worthy Shall Pass
    UNION ALL SELECT 29422, '54135', '54787,57779', 29421, 0, 0, 0, 0, '', '0:54787' -- Huo, the Spirit of Fire
    UNION ALL SELECT 29423, '54787', '54786', 29422, 0, 0, 0, 0, 'q_passion_of_shenzin_su', '0:61128' -- The Passion of Shen-zin Su
    UNION ALL SELECT 29521, '54786', '54975', 29423, 0, 0, 0, 0, '', '' -- The Singing Pools
    UNION ALL SELECT 29662, '55021', '55021', 29423, 29676, -29661, 0, 0, '', '1:73178x8' -- Stronger Than Reeds
    UNION ALL SELECT 29661, '54975', '54975', 29521, 29676, -29661, 0, 0, '', '0:55077' -- The Lesson of Dry Fur
    UNION ALL SELECT 29663, '54975', '54975', 29521, 29676, -29661, 0, 0, '', '0:55019x6' -- The Lesson of the Balanced Rock
    UNION ALL SELECT 29676, '54975', '55020', 29662, 0, 0, 0, 0, '', '' -- Finding an Old Friend
    UNION ALL SELECT 29677, '55020', '55020', 29676, 29678, -29677, 0, 0, '', '1:73184' -- The Sun Pearl
    UNION ALL SELECT 29666, '55020', '55020', 29676, 29678, -29677, 0, 0, '', '0:60411x6' -- The Sting of Learning
    UNION ALL SELECT 29678, '55020', '', 0, 0, 0, 0, 0, '', '0:55205,0:57476' -- Shu, the Spirit of Water
    UNION ALL SELECT 29679, '54975', '54975', 29678, 0, 0, 0, 0, '', '0:55212x5' -- A New Friend
    UNION ALL SELECT 29680, '54975', '55477', 29679, 0, 0, 0, 0, '', '3:57710' -- The Source of Our Livelihood
    UNION ALL SELECT 29769, '55477', '55477', 29680, 0, -29769, 0, 0, '', '0:55483x10' -- Rascals
    UNION ALL SELECT 29770, '55479', '55479', 29680, 0, -29769, 0, 0, '', '1:74295x3,1:74296x3,1:74297x3' -- Still Good!
    UNION ALL SELECT 29768, '55477', '55477', 29769, 29772, 0, 0, 0, '', '1:74298' -- Missing Mallet
    UNION ALL SELECT 29771, '55478', '55478', 29769, 29774, -29771, 0, 0, '', '1:74301x12' -- Stronger Than Wood
    UNION ALL SELECT 29772, '55477', '55477', 0, 29774, -29771, 0, 0, '', '0:55546' -- Raucous Rousing
    UNION ALL SELECT 29774, '55477', '55477', 29772, 0, 0, 0, 0, '', '0:55547,0:55548' -- Not In the Face!
    UNION ALL SELECT 29775, '55477', '54786', 29774, 0, 0, 0, 0, '', '3:59497' -- The Spirit and Body of Shen-zin Su
    UNION ALL SELECT 29776, '54786', '55583', 29775, 0, 0, 0, 0, '', '' -- Morning Breeze Village
    UNION ALL SELECT 29778, '55583', '55583', 29776, 0, -29778, 0, 0, '', '0:55600x5' -- Rewritten Wisdoms
    UNION ALL SELECT 29783, '55585', '55585', 29776, 0, -29778, 0, 0, '', '1:74624x12' -- Stronger Than Stone
    UNION ALL SELECT 29777, '55588', '55588', 29776, 0, -29778, 0, 0, '', '1:74615x8' -- Tools of the Enemy
    UNION ALL SELECT 29781, '55583,56134,65558', '55583,56134,65558', 29778, 29784, -29779, 0, 0, '', '1:74631x8' -- Monkey Advisory Warning
    UNION ALL SELECT 29780, '55583,56134,65558', '55583,56134,65558', 29778, 29784, -29779, 0, 0, '', '0:55634' -- Do No Evil
    UNION ALL SELECT 29779, '55583,56134,65558', '55583,56134,65558', 29778, 29784, -29779, 0, 0, '', '0:55632x20' -- The Direct Solution
    UNION ALL SELECT 29782, '', '55585', 29778, 29784, -29779, 0, 0, '', '' -- Stronger Than Bone
    UNION ALL SELECT 29784, '55583,56134,65558', '55595', 0, 0, 0, 0, 116992, '', '' -- Balanced Perspective
    UNION ALL SELECT 29785, '55595', '55592', 29784, 0, 0, 0, 0, 'q_wandering_isle_escort', '0:55666' -- Dafeng, the Spirit of Air
    UNION ALL SELECT 29786, '55595', '55586', 29785, 0, 0, 0, 0, '', '0:55786' -- Battle for the Skies
    UNION ALL SELECT 29787, '55586', '55672', 29786, 0, 0, 0, 105333, 'q_worthy_of_passing', '0:56274' -- Worthy of Passing
    UNION ALL SELECT 29788, '55672', '55672', 29787, 29790, -29788, 0, 0, '', '0:55640x8' -- Unwelcome Nature
    UNION ALL SELECT 29789, '55672', '55672', 29787, 29790, -29788, 0, 0, '', '1:74634x8' -- Small, But Significant
    UNION ALL SELECT 29790, '55672', '56662', 0, 0, 0, 0, 106623, 'q_wandering_isle_escort', '0:56688' -- Passing Wisdom
    UNION ALL SELECT 29791, '56662', '56012', 29790, 0, 0, 0, 0, 'q_wandering_isle_escort', '0:55939,0:56378' -- The Suffering of Shen-zin Su
    UNION ALL SELECT 29792, '56012', '55943', 29791, 0, 0, 0, 0, 'q_wandering_isle_escort', '0:59946,0:59947' -- Bidden to Greatness
    UNION ALL SELECT 30591, '55943', '55943', 29792, 30589, -30591, 0, 0, '', '0:55946x9' -- Preying on the Predators
    UNION ALL SELECT 29795, '60042', '60042', 29792, 30589, -30591, 0, 0, '', '1:80806x10' -- Stocking Stalks
    UNION ALL SELECT 30589, '60042', '60055', 0, 0, 0, 0, 0, '', '' -- Wrecking the Wreck
    UNION ALL SELECT 30590, '60055', '60055', 30589, 29796, -29793, 0, 0, '', '1:74955x6' -- Handle With Care
    UNION ALL SELECT 29793, '55942', '55942', 30589, 29796, -29793, 0, 0, '', '0:56007x8' -- Evil from the Seas
    UNION ALL SELECT 29796, '55942', '55944', 0, 0, 0, 0, 0, '', '' -- Urgent News
    UNION ALL SELECT 29794, '55944', '55944', 29796, 29798, -29665, 0, 0, '', '0:55999x3' -- None Left Behind
    UNION ALL SELECT 29797, '55944', '55944', 29796, 29798, -29665, 0, 0, '', '1:74958x8' -- Medical Supplies
    UNION ALL SELECT 29665, '55940', '55940', 29796, 29798, -29665, 0, 0, '', '0:56360x8' -- From Bad to Worse
    UNION ALL SELECT 29798, '55940', '56416', 0, 0, 0, 0, 0, '', '0:56009' -- An Ancient Evil
    UNION ALL SELECT 30767, '56416', '56418', 29798, 0, 0, 0, 0, 'q_wandering_isle_escort', '0:60727' -- Risking It All
    UNION ALL SELECT 29799, '56418', '56418', 30767, 0, 0, 0, 0, '', '0:56011' -- The Healing of Shen-zin Su
    UNION ALL SELECT 29800, '57739', '56013', 29799, 0, 0, 0, 0, '', '3:57741' -- New Allies
    UNION ALL SELECT 31450, '56013', '60566,60570', 29800, 0, 0, 0, 0, 'q_wandering_isle_departure', '0:64594' -- A New Fate
    UNION ALL SELECT 31012, '60570', '39605', 31450, 0, 0, 0, 120749, 'q_wandering_isle_departure', '' -- Joining the Horde
    UNION ALL SELECT 30987, '60566', '107574', 31450, 0, 0, 0, 120344, 'q_wandering_isle_departure', '' -- Joining the Alliance
    UNION ALL SELECT 31013, '39605', '39605', 31012, 0, 0, 0, 0, 'q_wandering_isle_departure', '0:62089' -- The Horde Way
),
checks AS
(
    SELECT r.quest_id, t.LogTitle,
        CASE
            WHEN t.ID IS NULL THEN 'missing quest'
            WHEN a.ID IS NULL THEN 'missing addon'
            WHEN t.ID NOT IN (30987,31012,31013) AND t.QuestSortID <> 5736 THEN 'unexpected zone'
            WHEN COALESCE((SELECT GROUP_CONCAT(s.id ORDER BY s.id) FROM creature_queststarter s WHERE s.quest=r.quest_id), '') <> r.starters THEN 'quest giver'
            WHEN COALESCE((SELECT GROUP_CONCAT(e.id ORDER BY e.id) FROM creature_questender e WHERE e.quest=r.quest_id), '') <> r.enders THEN 'turn-in NPC'
            WHEN r.quest_id=29782 AND NOT EXISTS (SELECT 1 FROM gameobject_queststarter WHERE quest=29782 AND id=209673) THEN 'missing pillar'
            WHEN r.quest_id=29678 AND ((t.Flags & 65536)=0 OR t.RewardNextQuest<>29679) THEN 'remote turn-in'
            -- Shu is turned in remotely. Huo, Ji and A New Fate have two markers each.
            WHEN r.quest_id<>29678 AND (
                SELECT COUNT(DISTINCT b.Idx1) FROM quest_poi b
                JOIN quest_poi_points p ON p.QuestID=b.QuestID AND p.Idx1=b.Idx1
                JOIN creature_questender e ON e.quest=b.QuestID
                JOIN creature c ON c.id=e.id AND c.map=b.MapID
                WHERE b.QuestID=r.quest_id AND b.ObjectiveIndex=-1
                  AND POW(c.position_x-p.X,2)+POW(c.position_y-p.Y,2)<=100
            )<>IF(r.quest_id IN (29422,29779,31450),2,1) THEN 'turn-in marker missing or too far from NPC'
            WHEN r.quest_id=29665 AND EXISTS (
                SELECT 1 FROM quest_poi WHERE QuestID=29665 AND ObjectiveIndex=-1 AND Idx1<>1
            ) THEN 'extra marker for Jojo in the forest'
            WHEN r.quest_id=31450 AND (t.FlagsEx & 2048)=0 THEN 'faction choice can be abandoned'
            WHEN r.quest_id IN (30987,31012) AND (t.FlagsEx & 4096)=0 THEN 'companion missing on login'
            WHEN a.PrevQuestID<>r.prev_id OR a.NextQuestID<>r.next_id OR a.ExclusiveGroup<>r.quest_group THEN 'quest order'
            WHEN a.AllowableClasses<>r.class_mask THEN 'class eligibility'
            WHEN a.SourceSpellID<>r.source_spell THEN 'accept spell'
            WHEN a.ScriptName<>r.quest_script THEN 'quest script'
            WHEN COALESCE((SELECT GROUP_CONCAT(CONCAT(o.Type,':',o.ObjectID,IF(o.Amount<>1,CONCAT('x',o.Amount),''))
                           ORDER BY o.Type,o.ObjectID) FROM quest_objectives o WHERE o.QuestID=r.quest_id),'')<>r.targets THEN 'objectives'
        END AS issue
    FROM route r
    LEFT JOIN quest_template t ON t.ID=r.quest_id
    LEFT JOIN quest_template_addon a ON a.ID=r.quest_id
)
SELECT quest_id, LogTitle, issue FROM checks WHERE issue IS NOT NULL ORDER BY quest_id;

-- Keep old alternatives, internal markers and the class hall out of the starting route.
SELECT s.quest, c.id AS creature, c.guid
FROM creature_queststarter s JOIN creature c ON c.id=s.id
WHERE c.map=860 AND s.quest IN (29404,29405,29407,29703,29773,30039,30040,30041,30042,30043,30044,30045,30454,30455,30817,30818,32396,40236);

-- These interactions span multiple tables and can fail independently of the quest relations.
WITH bindings (spell_id, script) AS
(
    SELECT 116421, 'spell_meditation_timer_bar'
    UNION ALL SELECT 108936, 'spell_li_fei_flying_shadow_kick'
    UNION ALL SELECT 105002, 'spell_isle_balloon_ride'
    UNION ALL SELECT 115334, 'spell_isle_gate_companion'
    UNION ALL SELECT 117783, 'spell_healing_shenzin_su'
)
SELECT b.spell_id, b.script AS missing_script
FROM bindings b LEFT JOIN spell_script_names s ON s.spell_id=b.spell_id AND s.ScriptName=b.script
WHERE s.spell_id IS NULL;

-- The menu, quest state and linked action must agree. Morning Breeze Village
-- has no objectives, so it already counts as complete while travelling.
WITH choices (creature_id, menu_id, quest_id, condition_id, spell_id) AS
(
    SELECT 55556, 13140, 29774, 9, 104017
    UNION ALL SELECT 54786, 13158, 29776, 28, 104396
    UNION ALL SELECT 56013, 13726, 31450, 9, 108897
)
SELECT m.quest_id, m.creature_id, m.menu_id, 'missing quest dialogue or action' AS issue
FROM choices m
LEFT JOIN creature_template t ON t.entry=m.creature_id AND t.gossip_menu_id=m.menu_id
    AND t.AIName='SmartAI' AND (t.npcflag & 1)<>0
LEFT JOIN gossip_menu_option o ON o.MenuId=m.menu_id AND o.OptionIndex=0 AND o.OptionType=1
LEFT JOIN conditions c ON c.SourceTypeOrReferenceId=15 AND c.SourceGroup=m.menu_id AND c.SourceEntry=0
    AND c.ConditionTypeOrReference=m.condition_id AND c.ConditionValue1=m.quest_id AND c.NegativeCondition=0
LEFT JOIN smart_scripts s ON s.entryorguid=m.creature_id AND s.source_type=0 AND s.event_type=62
    AND s.event_param1=m.menu_id AND s.event_param2=0
LEFT JOIN smart_scripts a ON a.entryorguid=m.creature_id AND a.source_type=0 AND a.id=s.link AND a.event_type=61
WHERE t.entry IS NULL OR o.MenuId IS NULL OR c.SourceGroup IS NULL OR a.id IS NULL
    OR NOT ((s.action_type=72 AND a.action_type=85 AND a.action_param1=m.spell_id AND a.target_type=7)
        OR (a.action_type=72 AND s.action_type=85 AND s.action_param1=m.spell_id AND s.target_type=7));

-- Restrict stored player lists to the four actors who address the player.
WITH listeners (sender, source_type, recipient) AS
(
    SELECT 60248, 0, 60245
    UNION ALL SELECT 60248, 0, 60253
    UNION ALL SELECT 5998603, 9, 60042
    UNION ALL SELECT 5998603, 9, 55943
)
SELECT l.sender, l.recipient, 'missing SmartAI listener' AS issue
FROM listeners l
LEFT JOIN creature_template t ON t.entry=l.recipient AND t.AIName='SmartAI'
LEFT JOIN smart_scripts s ON s.entryorguid=l.sender AND s.source_type=l.source_type
    AND s.action_type=100 AND s.action_param1=1 AND s.target_type=11 AND s.target_param1=l.recipient
WHERE t.entry IS NULL OR s.entryorguid IS NULL
UNION ALL
SELECT s.entryorguid, s.target_param1, 'unrestricted target list'
FROM smart_scripts s
WHERE (s.entryorguid,s.source_type) IN ((7750,2),(60248,0),(5998603,9))
    AND s.action_type=100 AND s.target_type=11 AND s.target_param1=0;
