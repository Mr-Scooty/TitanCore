-- Run against the hotfixes database. The result should be empty.
-- 2442913102 is the ItemSparse table hash for client build 26972.
WITH quest_items (entry, quality) AS
(
    SELECT 132251, 1 -- Letter to Anduin
    UNION ALL SELECT 141411, 2 -- Translocation Anomaly Neutralization Crystal
)
SELECT 'Missing quest item or client hotfix' AS problem, q.entry
FROM quest_items q LEFT JOIN item_sparse s ON s.ID = q.entry
LEFT JOIN hotfix_data h ON h.TableHash = 2442913102 AND h.RecordId = q.entry AND h.Deleted = 0
WHERE s.ID IS NULL OR s.Display = '' OR s.OverallQualityID <> q.quality OR s.Stackable <> 1 OR h.Id IS NULL;
