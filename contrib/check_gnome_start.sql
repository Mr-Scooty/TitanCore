-- Read-only checks for the Gnomeregan escape, New Tinkertown and the road to Kharanos.
-- Run against the updated 7.3.5 world database. Each result should be empty.
-- The objective column lists type, object ID and amount in storage order.
WITH route (quest_id, starter, ender, prev_id, next_id, class_mask, objectives) AS
(
    SELECT 27670, 45966, 45966, 0, 0, 0, '0:46363:6' -- Pinned Down
    UNION ALL SELECT 28167, 45966, 47250, 27670, 0, 0, '' -- Report to Carvo Blastbolt
    UNION ALL SELECT 27671, 47250, 47250, 28167, 0, 0, '0:46268:6' -- See to the Survivors
    UNION ALL SELECT 28169, 47250, 46274, 27671, 0, 0, '' -- Withdraw to the Loading Room!
    UNION ALL SELECT 27635, 46274, 46255, 28169, 0, 0, '3:46185:1' -- Decontamination
    UNION ALL SELECT 27674, 46255, 42396, 27635, 0, 0, '0:46293:1' -- To the Surface
    UNION ALL SELECT 26203, 42396, 42324, 27674, 0, 1, '' -- The Future of Gnomeregan
    UNION ALL SELECT 26425, 42324, 42317, 26203, 26208, 1, '' -- Meet the High Tinker
    UNION ALL SELECT 41217, 42396, 103614, 27674, 0, 4, '' -- The Future of Gnomeregan
    UNION ALL SELECT 41218, 103614, 42317, 41217, 26208, 4, '' -- Meet the High Tinker
    UNION ALL SELECT 26206, 42396, 42366, 27674, 0, 8, '' -- The Future of Gnomeregan
    UNION ALL SELECT 26423, 42366, 42317, 26206, 26208, 8, '' -- Meet the High Tinker
    UNION ALL SELECT 26199, 42396, 42323, 27674, 0, 16, '' -- The Future of Gnomeregan
    UNION ALL SELECT 26422, 42323, 42317, 26199, 26208, 16, '' -- Meet the High Tinker
    UNION ALL SELECT 26197, 42396, 42331, 27674, 0, 128, '' -- The Future of Gnomeregan
    UNION ALL SELECT 26421, 42331, 42317, 26197, 26208, 128, '' -- Meet the High Tinker
    UNION ALL SELECT 26202, 42396, 460, 27674, 0, 256, '' -- The Future of Gnomeregan
    UNION ALL SELECT 26424, 460, 42317, 26202, 26208, 256, '' -- Meet the High Tinker
    UNION ALL SELECT 31135, 42396, 63238, 27674, 0, 512, '' -- The Future of Gnomeregan
    UNION ALL SELECT 31137, 63238, 42317, 31135, 26208, 512, '' -- Meet the High Tinker
    UNION ALL SELECT 26208, 42317, 42317, 0, 0, 0, '0:42463:1' -- The Fight Continues
    UNION ALL SELECT 26566, 42317, 42553, 26208, 0, 0, '' -- A Triumph of Gnomish Ingenuity
    UNION ALL SELECT 26222, 42553, 42553, 26566, 0, 0, '1:57764:7' -- Scrounging for Parts
    UNION ALL SELECT 26205, 42553, 42553, 26222, 0, 0, '0:42563:5' -- A Job for the Multi-Bot
    UNION ALL SELECT 26264, 42611, 42611, 26222, 0, 0, '1:57987:6' -- What's Left Behind
    UNION ALL SELECT 26265, 42630, 42630, 26222, 0, 0, '0:42185:6' -- Dealing with the Fallout
    UNION ALL SELECT 26316, 42489, 42708, 0, 0, 0, '' -- What's Keeping Jessup?
    UNION ALL SELECT 26284, 42708, 42708, 26316, 0, 0, '0:42645:6' -- Missing in Action
    UNION ALL SELECT 26285, 42708, 42708, 26316, 0, 0, '1:58202:7' -- Get Me Explosives Back!
    UNION ALL SELECT 26318, 42708, 42708, 0, 0, 0, '2:204042:1,0:42773:1' -- Finishin' the Job
    UNION ALL SELECT 26329, 42708, 42317, 26318, 0, 0, '1:58178:1' -- One More Thing
    UNION ALL SELECT 26331, 42317, 42317, 26329, 0, 0, '0:42223:8' -- Crushcog's Minions
    UNION ALL SELECT 26333, 42491, 42491, 26329, 0, 0, '0:42224:5' -- No Tanks!
    UNION ALL SELECT 26339, 42366, 42353, 0, 0, 0, '' -- Staging in Brewnall
    UNION ALL SELECT 26342, 42353, 42353, 26339, 0, 0, '0:42796:5' -- Paint it Black
    UNION ALL SELECT 26364, 42353, 42353, 26342, 0, 0, '0:42860:1,3:42849:1' -- Down with Crushcog!
    UNION ALL SELECT 26373, 42353, 40950, 26364, 0, 0, '' -- On to Kharanos
    UNION ALL SELECT 26380, 42933, 1247, 0, 0, 0, '1:58271:1' -- Bound for Kharanos
),
checks AS
(
    SELECT r.quest_id,
        CASE
            WHEN q.ID IS NULL OR (r.quest_id<>26380 AND q.QuestSortID<>6457) THEN 'quest or zone'
            WHEN (q.AllowableRaces & 64)=0 OR COALESCE(a.AllowableClasses,0)<>r.class_mask THEN 'race or class'
            WHEN COALESCE(a.PrevQuestID,0)<>r.prev_id OR COALESCE(a.NextQuestID,0)<>r.next_id THEN 'prerequisite or follow-up'
            WHEN NOT EXISTS (SELECT 1 FROM creature_queststarter WHERE quest=r.quest_id AND id=r.starter)
                OR EXISTS (SELECT 1 FROM creature_queststarter WHERE quest=r.quest_id AND id<>r.starter) THEN 'quest giver'
            WHEN NOT EXISTS (SELECT 1 FROM creature_questender WHERE quest=r.quest_id AND id=r.ender) THEN 'quest turn-in'
            WHEN NOT EXISTS (
                SELECT 1 FROM quest_poi b JOIN quest_poi_points p USING (QuestID,Idx1)
                JOIN creature c ON c.id=r.ender AND c.map=b.MapID
                WHERE b.QuestID=r.quest_id AND b.ObjectiveIndex=-1 AND c.PhaseId=0
                  AND POW(c.position_x-p.X,2)+POW(c.position_y-p.Y,2)<=144
            ) THEN 'turn-in marker or NPC phase'
            WHEN COALESCE((SELECT GROUP_CONCAT(CONCAT(o.Type,':',o.ObjectID,':',o.Amount) ORDER BY o.StorageIndex)
                           FROM quest_objectives o WHERE o.QuestID=r.quest_id),'')<>r.objectives THEN 'objectives'
        END AS issue
    FROM route r LEFT JOIN quest_template q ON q.ID=r.quest_id LEFT JOIN quest_template_addon a ON a.ID=r.quest_id
)
SELECT * FROM checks WHERE issue IS NOT NULL;

-- The three sets of parallel quests must each converge before the next leg.
WITH gates (quest_id, required_ids) AS
(
    SELECT 26316, '26205,26264,26265'
    UNION ALL SELECT 26318, '26284,26285'
    UNION ALL SELECT 26339, '26331,26333'
)
SELECT g.quest_id, 'prerequisites' AS issue
FROM gates g LEFT JOIN conditions c ON c.SourceTypeOrReferenceId=19 AND c.SourceEntry=g.quest_id
    AND c.ConditionTypeOrReference=8 AND c.NegativeCondition=0
GROUP BY g.quest_id,g.required_ids
HAVING COUNT(DISTINCT c.ElseGroup)<>1 OR GROUP_CONCAT(c.ConditionValue1 ORDER BY c.ConditionValue1)<>g.required_ids;

WITH actors (entry, script) AS
(
    SELECT 46185, 'npc_sanitron_500'
    UNION ALL SELECT 42598, 'npc_gs_9x_multi_bot'
    UNION ALL SELECT 42849, 'npc_mekkatorque_iceflow_lake'
    UNION ALL SELECT 42839, 'npc_razlo_crushcog'
    UNION ALL SELECT 42929, 'npc_crushcog_orbital_target'
)
SELECT a.entry, a.script AS missing_script
FROM actors a LEFT JOIN creature_template t ON t.entry=a.entry AND t.ScriptName=a.script AND t.AIName=''
WHERE t.entry IS NULL;

SELECT 'Sanitron quest gate' AS issue WHERE NOT EXISTS (
    SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=46185 AND SourceEntry=86106
      AND ConditionTypeOrReference=9 AND ConditionValue1=27635 AND NegativeCondition=0)
UNION ALL SELECT 'Hunter guide destination' WHERE NOT EXISTS (
    SELECT 1 FROM smart_scripts WHERE source_type=0 AND entryorguid=103618 AND event_type=40
      AND event_param2=103618 AND event_param1=(SELECT MAX(pointid) FROM waypoints WHERE entry=103618))
UNION ALL SELECT 'Detonator' WHERE NOT EXISTS (
    SELECT 1 FROM gameobject_template t JOIN smart_scripts s ON s.entryorguid=t.entry AND s.source_type=1
    WHERE t.entry=204042 AND t.AIName='SmartGameObjectAI' AND t.Data1=26318 AND s.event_type=70 AND s.event_param1=2
      AND s.action_type=45 AND s.action_param1=1 AND s.action_param2=1 AND s.target_param1=42739)
UNION ALL SELECT 'Collapsing Boulders' WHERE (SELECT COUNT(*) FROM gameobject WHERE id=204047 AND map=0)<>1;
