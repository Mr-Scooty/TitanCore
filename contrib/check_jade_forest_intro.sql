-- Jade Forest introductions through the handoffs to Lorewalker Cho at Dawn's Blossom.
-- Run on the updated world database. All result sets should be empty.
-- A negative starter or ender means a gameobject. Zero denotes an offer or turn-in
-- without a specific NPC, including the two self-rewarded assignments.
-- Objectives are type, object, amount and flags in quest log storage order.
WITH route (id, faction, starter, ender, prev_id, next_id, exclusive_group, followup, item, reward_spell, objectives, script) AS
(
    -- Alliance
    SELECT 49864, 'A', 0, 0, 0, 0, 0, 0, 156477, 259080, '0:131032:1:0', '' -- Wars on Two Fronts
    UNION ALL SELECT 29547, 'A', 0, 55789, 0, 29548, 29547, 29548, 0, 0, '0:55567:1:0', '' -- The King's Command
    UNION ALL SELECT 49556, 'A', -206111, 55789, 0, 29548, 29547, 29548, 0, 0, '0:55567:1:0', '' -- Hero's Call: Jade Forest!
    UNION ALL SELECT 49866, 'A', 0, 55789, 0, 29548, 29547, 29548, 0, 0, '0:55567:1:0', '' -- To Pandaria!
    UNION ALL SELECT 29548, 'A', 55789, 66292, 0, 0, 0, 31732, 0, 0, '0:66292:1:0', '' -- The Mission
    UNION ALL SELECT 31732, 'A', 66292, 66292, 29548, 0, 0, 31733, 0, 0, '0:66398:60:0,0:66397:8:0,0:66400:1:0,0:66401:1:0', '' -- Unleash Hell
    UNION ALL SELECT 31733, 'A', 66292, 54616, 31732, 0, 0, 0, 0, 0, '0:67061:1:0', '' -- Touching Ground
    UNION ALL SELECT 30069, 'A', 54616, 54617, 31733, 0, -30069, 0, 0, 0, '0:66290:4:0,0:66282:6:0', '' -- No Plan Survives Contact with the Enemy
    UNION ALL SELECT 31734, 'A', 54616, 54617, 31733, 0, -30069, 0, 89612, 0, '0:66339:5:0', '' -- Welcome Wagons
    UNION ALL SELECT 31735, 'A', 54617, 54617, 30069, 0, 0, 0, 89624, 131014, '0:66383:1:0,0:66384:1:0,0:66396:1:1', '' -- The Right Tool For The Job
    UNION ALL SELECT 31736, 'A', 54617, 65910, 31735, 0, -31736, 0, 0, 130866, '0:65910:1:0', '' -- Envoy of the Alliance
    UNION ALL SELECT 31737, 'A', 54617, 66296, 31735, 0, -31736, 0, 0, 130815, '0:66423:10:0,0:66424:5:0', '' -- The Cost of War
    UNION ALL SELECT 31738, 'A', 65910, 65910, 31736, 0, -31738, 0, 0, 0, '0:59979:12:0', '' -- Pillaging Peons
    UNION ALL SELECT 29552, 'A', 54614, 54614, 31736, 0, -31738, 0, 0, 0, '0:54929:6:0', '' -- Critical Condition
    UNION ALL SELECT 31739, 'A', 64596, 66199, 31736, 0, 0, 31740, 0, 0, '0:64354:6:0', '' -- Priorities!
    UNION ALL SELECT 31740, 'A', 66199, 65910, 31739, 0, -31738, 0, 0, 0, '0:66213:1:1', '' -- Koukou's Rampage
    UNION ALL SELECT 31742, 'A', 54617, 54616, 31738, 0, -31741, 0, 0, 0, '0:66274:1:1,0:66275:1:1', '' -- Fractured Forces
    UNION ALL SELECT 31743, 'A', 54617, 54616, 31738, 0, -31741, 0, 89602, 0, '0:66303:1:0,0:66304:1:0,0:66302:1:0,0:66301:1:0', '' -- Smoke Before Fire
    UNION ALL SELECT 31741, 'A', 65910, 54616, 31738, 0, -31741, 0, 0, 0, '0:66267:15:0', '' -- Twinspire Keep
    UNION ALL SELECT 31744, 'A', 65910, 54616, 31738, 0, -31741, 0, 0, 0, '0:66366:8:0', '' -- Unfair Trade
    UNION ALL SELECT 30070, 'A', 54616, 54617, 31741, 0, 0, 31745, 0, 0, '0:66276:1:0', '' -- The Fall of Ga'trul
    UNION ALL SELECT 31745, 'A', 54617, 66292, 30070, 0, 0, 0, 0, 130891, '0:67070:1:0', '' -- Onward and Inward
    -- Spirits of the Water
    UNION ALL SELECT 29555, 'A', 66292, 54615, 31745, 0, -29555, 29553, 0, 0, '0:55161:3:0,0:55168:1:12,0:55155:1:12,1:89603:1:1,0:55167:1:12', 'quest_jade_vanguard' -- The White Pawn
    UNION ALL SELECT 29556, 'A', 66292, 54615, 31745, 0, -29555, 0, 0, 0, '0:66153:14:0', 'quest_jade_vanguard' -- Hozen Aren't Your Friends, Hozen Are Your Enemies
    UNION ALL SELECT 29553, 'A', 54615, 59022, 29555, 0, 0, 0, 0, 0, '', 'quest_jade_vanguard' -- The Missing Admiral
    UNION ALL SELECT 29558, 'A', 55196, 55196, 29553, 0, -29558, 29759, 0, 0, '0:55193:12:0', '' -- The Path of War
    UNION ALL SELECT 29559, 'A', 55196, 55196, 29553, 0, -29558, 29759, 0, 0, '0:55201:6:0', '' -- Freeing Our Brothers
    UNION ALL SELECT 29560, 'A', 55196, 55196, 29553, 0, -29558, 29759, 0, 0, '1:74033:8:0', '' -- Ancient Power
    UNION ALL SELECT 29759, 'A', 55196, 55196, 29558, 0, 0, 29562, 0, 0, '1:79753:1:1', '' -- Kung Din
    UNION ALL SELECT 29562, 'A', 55196, 56222, 29759, 0, 0, 0, 0, 113087, '0:55195:10:0', 'quest_jade_jailbreak' -- Jailbreak
    -- Pearlfin Village and the SI:7 reports
    UNION ALL SELECT 29883, 'A', 66949, 66949, 29562, 0, -29883, 0, 0, 0, '0:59058:1:0,0:56693:1:0,0:56690:1:0,0:54960:1:0', 'quest_jade_pearlfin' -- The Pearlfin Situation
    UNION ALL SELECT 29885, 'A', 66949, 66949, 29562, 0, -29883, 0, 0, 0, '1:73368:6:0', 'quest_jade_pearlfin' -- Road Rations
    UNION ALL SELECT 29762, 'A', 56222, 56222, 29883, 0, -29762, 0, 0, 0, '1:79811:8:0', '' -- Family Heirlooms
    UNION ALL SELECT 29887, 'A', 59058, 59058, 29883, 0, -29762, 0, 0, 0, '1:79807:1:0,1:79808:1:0,1:79809:1:0,1:79810:1:0', 'quest_jade_pearlfin' -- The Elder's Instruments
    UNION ALL SELECT 29894, 'A', 59058, 56222, 29762, 0, 0, 0, 0, 0, '0:56398:1:0,0:54894:1:0', 'quest_jade_pearlfin' -- Spirits of the Water
    UNION ALL SELECT 29733, 'A', 55333, 55333, 29894, 0, 0, 0, 0, 0, '0:67152:1:0', 'quest_jade_report' -- SI:7 Report: Lost in the Woods
    UNION ALL SELECT 29725, 'A', 55282, 55282, 29733, 0, 0, 0, 0, 0, '0:55349:1:0,0:55350:1:0,0:55351:1:0,0:55352:1:0', 'quest_jade_report' -- SI:7 Report: Fire From the Sky
    UNION ALL SELECT 29726, 'A', 55284, 55284, 29725, 0, 0, 0, 0, 0, '2:209615:1:0,0:55378:1:0,0:55380:1:0,0:55381:1:0', 'quest_jade_report' -- SI:7 Report: Hostile Natives
    UNION ALL SELECT 29727, 'A', 55283, 55283, 29726, 0, 0, 0, 0, 0, '0:55408:1:0', 'quest_jade_report' -- SI:7 Report: Take No Prisoners
    UNION ALL SELECT 29903, 'A', 60970, 60970, 29727, 0, 0, 29904, 0, 0, '0:56601:9:0', '' -- A Perfect Match
    UNION ALL SELECT 29904, 'A', 60970, 60970, 29903, 0, 0, 29905, 0, 0, '0:56655:24:0', 'quest_jade_training' -- Bigger Fish to Fry
    UNION ALL SELECT 29905, 'A', 60970, 54960, 29904, 0, -29905, 0, 0, 0, '0:55461:15:0', 'quest_jade_slingtail_assault' -- Let Them Burn
    UNION ALL SELECT 29906, 'A', 60970, 54960, 29904, 0, -29905, 0, 0, 0, '0:54868:1:1', 'quest_jade_slingtail_assault' -- Carp Diem
    -- The White Pawn
    UNION ALL SELECT 29888, 'A', 56222, -209845, 29727, 0, 0, 29889, 0, 0, '', '' -- Seek Out the Lorewalker
    UNION ALL SELECT 29889, 'A', -209845, 54961, 29888, 0, 0, 31130, 0, 0, '0:56260:1:0', 'quest_jade_visit' -- Borrowed Brew
    UNION ALL SELECT 31130, 'A', 54961, 56287, 29889, 0, 0, 0, 0, 0, '0:63140:1:0,0:63141:1:0,0:63142:1:0', 'quest_jade_visit' -- A Visit with Lorewalker Cho
    UNION ALL SELECT 29891, 'A', 56287, 56287, 31130, 0, -29891, 0, 0, 0, '0:56304:8:0,1:76129:1:0', 'quest_jade_potency' -- Potency
    UNION ALL SELECT 29892, 'A', 56287, 56287, 31130, 0, -29891, 0, 0, 0, '1:76107:5:0', '' -- Body
    UNION ALL SELECT 29893, 'A', 56287, 56287, 31130, 0, -29891, 0, 76128, 0, '1:76115:8:0', '' -- Hue
    UNION ALL SELECT 29890, 'A', 56287, 56434, 29891, 0, 0, 0, 0, 0, '0:56269:1:0', 'quest_jade_finding_center' -- Finding Your Center
    UNION ALL SELECT 29898, 'A', 56434, 56433, 29890, 0, -29898, 0, 0, 106172, '0:56457:1:0,0:56458:1:0,0:56459:1:0,0:56460:1:0', '' -- Sacred Waters
    UNION ALL SELECT 29899, 'A', 56432, 56432, 29890, 0, -29898, 0, 0, 106172, '0:56444:6:0', '' -- Rest in Peace
    UNION ALL SELECT 29900, 'A', 56433, 56432, 29890, 0, -29898, 0, 0, 106172, '1:79875:1:0,0:56441:1:1', '' -- An Ancient Legend
    UNION ALL SELECT 29901, 'A', 56432, 60970, 29898, 0, -29905, 0, 0, 0, '0:56485:1:0', 'quest_jade_anduins_decision' -- Anduin's Decision
    UNION ALL SELECT 29922, 'A', 54960, 63577, 29905, 0, 0, 0, 0, 124222, '0:56737:1:0', 'quest_jade_dawns_blossom' -- In Search of Wisdom
    -- Horde
    UNION ALL SELECT 49846, 'H', 0, 0, 0, 0, 0, 0, 155918, 259058, '0:131032:1:0', '' -- Wars on Two Fronts
    UNION ALL SELECT 29611, 'H', 0, 54870, 0, 31853, 29611, 31853, 0, 0, '0:54870:1:0', '' -- The Art of War
    UNION ALL SELECT 29612, 'H', 0, 54870, 0, 31853, 29611, 31853, 0, 0, '0:54870:1:0', '' -- The Art of War
    UNION ALL SELECT 49538, 'H', -206109, 54870, 0, 31853, 29611, 31853, 0, 175293, '0:54870:1:24', '' -- Warchief's Command: Jade Forest!
    UNION ALL SELECT 49852, 'H', 0, 54870, 0, 31853, 29611, 31853, 0, 175293, '0:54870:1:0', '' -- To Pandaria!
    UNION ALL SELECT 31853, 'H', 54870, 55054, 0, 0, 0, 29690, 0, 0, '', '' -- All Aboard!
    UNION ALL SELECT 29690, 'H', 55054, 55135, 31853, 0, 0, 31765, 0, 0, '0:67040:1:0', '' -- Into the Mists
    UNION ALL SELECT 31765, 'H', 55135, 66667, 29690, 0, 0, 31766, 0, 0, '0:66200:80:0,0:66203:9:0', '' -- Paint it Red!
    UNION ALL SELECT 31766, 'H', 66667, 66190, 31765, 0, 0, 31767, 0, 0, '0:66646:1:0', '' -- Touching Ground
    UNION ALL SELECT 31767, 'H', 66190, 66646, 31766, 0, -31767, 31769, 0, 0, '0:66285:15:0', '' -- Finish Them!
    UNION ALL SELECT 31768, 'H', 66190, 66646, 31766, 0, -31767, 31769, 89605, 0, '0:66308:10:0', '' -- Fire Is Always the Answer
    UNION ALL SELECT 31769, 'H', 66646, 66656, 31767, 0, 0, 0, 89769, 131354, '0:66554:1:0,0:66555:1:0,0:66556:1:0,0:66283:1:0', '' -- The Final Blow!
    UNION ALL SELECT 31770, 'H', 66656, 66220, 31769, 0, -31770, 0, 0, 0, '0:66220:1:0', '' -- You're Either With Us Or...
    UNION ALL SELECT 31771, 'H', 66657, 66665, 31769, 0, -31770, 0, 0, 131470, '0:66425:20:0,0:66426:7:0', '' -- Face to Face With Consequence
    UNION ALL SELECT 29694, 'H', 66656, 66845, 31769, 0, -31770, 31774, 0, 0, '0:55141:1:0,0:55146:1:0,0:55162:1:0,0:55170:1:0', '' -- Regroup!
    UNION ALL SELECT 31772, 'N', 66660, 66848, 31769, 0, 31772, 0, 0, 0, '0:66873:6:0', '' -- Priorities!
    UNION ALL SELECT 31978, 'N', 66662, 66848, 31769, 0, 31772, 0, 0, 0, '0:66873:6:0', '' -- Priorities!
    UNION ALL SELECT 31773, 'H', 66841, 66665, 31769, 0, 0, 0, 0, 131470, '0:66668:10:0', '' -- Prowler Problems
    -- First Contact
    UNION ALL SELECT 31774, 'H', 66845, 55403, 31770, 0, 0, 29765, 0, 139962, '', '' -- Seeking Zin'jun
    UNION ALL SELECT 29765, 'H', 55403, 55497, 31774, 0, 0, 29804, 0, 0, '1:74160:1:0,1:74161:1:0,1:74162:1:0,1:74163:1:0', 'quest_jade_zinjun' -- Cryin' My Eyes Out
    UNION ALL SELECT 29743, 'N', -212181, 0, 31774, 0, 0, 0, 0, 0, '0:55379:1:0,0:55383:1:0,0:55388:1:0,0:55392:1:0', '' -- Monstrosity
    UNION ALL SELECT 29804, 'H', 55497, 65999, 29765, 0, 0, 0, 0, 0, '0:55509:1:1', 'quest_jade_zinjun' -- Seein' Red
    UNION ALL SELECT 31775, 'H', 65999, 65999, 29804, 0, -31775, 0, 0, 0, '0:65841:15:0', '' -- Assault on the Airstrip
    UNION ALL SELECT 31776, 'H', 65999, 65999, 29804, 0, -31775, 0, 0, 0, '0:65901:1:1,0:65880:1:1,0:65881:1:1', '' -- Strongarm Tactics
    UNION ALL SELECT 31778, 'H', 65998, 65998, 29804, 0, -31775, 0, 0, 0, '0:65974:12:0', '' -- Unreliable Allies
    UNION ALL SELECT 31777, 'H', 55521, 55521, 29804, 0, -31775, 0, 0, 0, '0:65843:12:0', '' -- Choppertunity
    UNION ALL SELECT 31779, 'H', 65999, -215844, 31775, 0, 0, 31999, 0, 131663, '0:66052:1:1', 'quest_jade_darkness_within' -- The Darkness Within
    UNION ALL SELECT 31999, 'H', -215844, 55172, 31779, 0, 0, 0, 0, 0, '', '' -- Nazgrim's Command
    -- Strange Bedfellows
    UNION ALL SELECT 29815, 'H', 55180, 55180, 31999, 0, 0, 29827, 0, 0, '1:74621:8:0', '' -- Forensic Science
    UNION ALL SELECT 29827, 'H', 55180, 55180, 29815, 0, -29827, 0, 0, 0, '0:55707:25:0,0:55701:25:0', '' -- Acid Rain
    UNION ALL SELECT 29821, 'H', 55521, 62923, 31999, 0, 0, 31112, 84157, 0, '', '' -- Missed Me By... That Much!
    UNION ALL SELECT 31112, 'N', 62923, 55521, 29821, 0, -29827, 0, 84157, 0, '1:74623:5:0', '' -- They're So Thorny!
    UNION ALL SELECT 29822, 'H', 55172, 55768, 29827, 0, 0, 31121, 0, 0, '0:55622:1:1,0:63058:1:0,0:63059:1:0', 'quest_jade_lay_of_the_land' -- Lay of the Land
    UNION ALL SELECT 31121, 'H', 55768, 55768, 29822, 0, 0, 31132, 0, 0, '0:63114:1:0', 'quest_jade_lesson' -- Stay a While, and Listen
    UNION ALL SELECT 31132, 'H', 55768, 63217, 31121, 0, 0, 31134, 0, 0, '', 'quest_jade_lesson' -- A Mile in My Shoes
    UNION ALL SELECT 31134, 'H', 63217, 63217, 31132, 0, 0, 0, 0, 0, '0:63235:1:0,0:63236:1:0,0:63237:1:0', '' -- If These Stones Could Speak
    UNION ALL SELECT 31152, 'H', 63217, 63307, 31134, 0, 0, 0, 0, 0, '0:63305:1:0', 'quest_jade_family' -- Peering Into the Past
    UNION ALL SELECT 31167, 'H', 63307, 63307, 31152, 0, 0, 29879, 0, 0, '0:63344:1:0', 'quest_jade_family' -- Family Tree
    -- Grookin Hill and the scouting reports
    UNION ALL SELECT 29879, 'H', 63307, 56313, 31167, 0, 0, 29935, 0, 0, '0:56183:5:0,1:75202:5:0', '' -- Swallowed Whole
    UNION ALL SELECT 29935, 'H', 56313, 56336, 29879, 0, 0, 29936, 85507, 0, '', '' -- Orders are Orders
    UNION ALL SELECT 29933, 'H', 56351, 56336, 29879, 0, 0, 0, 0, 0, '1:76173:30:0', '' -- The Bees' Knees
    UNION ALL SELECT 29924, 'H', 56327, 0, 29879, 0, 0, 0, 0, 0, '0:56329:1:1', '' -- Kill Kher Shan
    UNION ALL SELECT 31241, 'N', 63748, 56336, 29879, 0, 0, 0, 0, 0, '1:85784:6:0', '' -- Wicked Wikkets
    UNION ALL SELECT 31261, 'N', 0, 56336, 0, 0, 0, 0, 85783, 0, '', '' -- Captain Jack's Dead
    UNION ALL SELECT 29936, 'H', 56336, 56339, 29935, 0, 0, 29941, 76305, 0, '0:56403:1:0', 'quest_jade_instant_messaging' -- Instant Messaging
    UNION ALL SELECT 29941, 'H', 56339, 56339, 29936, 0, 0, 0, 0, 0, '0:56340:1:0,0:56477:1:0,0:56478:1:0,0:56336:1:0', '' -- Beyond the Horizon
    UNION ALL SELECT 29937, 'H', 56406, 56406, 29941, 0, 0, 29939, 0, 0, '1:76225:6:0', '' -- Furious Fowl
    UNION ALL SELECT 31239, 'H', 56336, 56336, 29941, 0, -29939, 0, 0, 0, '0:56289:7:0', '' -- What's in a Name Name?
    UNION ALL SELECT 29939, 'H', 56406, 56406, 29937, 0, -29939, 0, 76262, 106387, '1:76260:5:0', '' -- Boom Bait
    UNION ALL SELECT 29942, 'H', 56358, 56358, 29937, 0, -29939, 0, 0, 93425, '1:76420:4:0', '' -- Silly Wikket, Slickies are for Hozen
    UNION ALL SELECT 29971, 'H', 56406, 55647, 29939, 0, 0, 0, 0, 0, '', '' -- The Scouts Return
    UNION ALL SELECT 29730, 'H', 55648, 55648, 29971, 0, 0, 0, 0, 0, '2:209615:1:0,0:55378:1:0,0:55381:1:0', 'quest_jade_report' -- Scouting Report: Hostile Natives
    UNION ALL SELECT 29731, 'H', 55646, 55646, 29730, 0, 0, 0, 0, 0, '0:55770:1:0', 'quest_jade_report' -- Scouting Report: On the Right Track
    UNION ALL SELECT 29823, 'H', 55648, 55648, 29731, 0, 0, 0, 0, 0, '0:55693:1:0', 'quest_jade_report' -- Scouting Report: The Friend of My Enemy
    UNION ALL SELECT 29824, 'H', 55647, 55647, 29823, 0, 0, 0, 0, 106409, '0:55667:1:0', 'quest_jade_report' -- Scouting Report: Like Jinyu in a Barrel
    UNION ALL SELECT 29943, 'H', 56339, 56490, 29824, 0, 0, 29966, 0, 94535, '0:56303:8:0', '' -- Guerrillas in our Midst
    UNION ALL SELECT 29968, 'H', 56406, 56406, 29824, 0, 0, 29967, 0, 0, '1:76333:7:0', 'quest_jade_green_energy' -- Green-ish Energy
    UNION ALL SELECT 29967, 'H', 56406, 56525, 29968, 0, -29966, 0, 0, 0, '0:56620:10:0', 'quest_jade_doonamite' -- Boom Goes the Doonamite!
    UNION ALL SELECT 29966, 'H', 56490, 56339, 29943, 0, -29966, 30015, 76336, 0, '0:56509:1:0', '' -- Burning Down the House
    UNION ALL SELECT 30015, 'H', 56339, 63577, 29966, 0, 0, 0, 76761, 124222, '', 'quest_jade_dawns_blossom' -- Dawn's Blossom
), objectives AS
(
    SELECT o.QuestID, MAX(o.Type = 1) AS needs_items,
           GROUP_CONCAT(CONCAT_WS(':', o.Type, o.ObjectID, o.Amount, o.Flags)
                                  ORDER BY o.StorageIndex, o.ID) AS signature
    FROM quest_objectives o JOIN route r ON r.id = o.QuestID
    GROUP BY o.QuestID
)
SELECT 'Quest chain, objective, script, dialogue or interaction mismatch' AS problem, r.id, q.LogTitle
FROM route r
LEFT JOIN quest_template q ON q.ID = r.id
LEFT JOIN quest_template_addon a ON a.ID = r.id
LEFT JOIN objectives o ON o.QuestID = r.id
LEFT JOIN quest_offer_reward reward ON reward.ID = r.id
LEFT JOIN quest_request_items request ON request.ID = r.id
WHERE q.ID IS NULL OR q.MinLevel <> 80
   OR COALESCE(TRIM(q.QuestDescription), '') = ''
   OR (r.id NOT IN (49846,49864) AND COALESCE(TRIM(reward.RewardText), '') = '')
   -- Non-item quests with a progress greeting also use the request window.
   OR ((o.needs_items OR r.id IN (
        29548,29552,29556,29558,29559,29562,29694,29725,29726,29727,29730,29731,29733,29823,29824,
        29827,29883,29894,29898,29899,29901,29903,29904,29905,29906,29922,29941,29943,29966,29967,
        30069,30070,31121,31130,31134,31167,31732,31733,31734,31735,31737,31738,31739,31740,31741,
        31742,31743,31744,31765,31766,31767,31768,31771,31773,31775,31776,31777,31778,31779))
       AND COALESCE(TRIM(request.CompletionText), '') = '')
   OR q.AllowableRaces <> CASE r.faction WHEN 'A' THEN 824181837 WHEN 'H' THEN 234881970 ELSE 18446744073709551615 END
   OR q.MaxScalingLevel <> CASE WHEN r.id IN (49846,49852,49864,49866) THEN 255 ELSE 90 END
   OR COALESCE(a.PrevQuestID, 0) <> r.prev_id OR COALESCE(a.NextQuestID, 0) <> r.next_id
   OR COALESCE(a.ExclusiveGroup, 0) <> r.exclusive_group OR COALESCE(a.ScriptName, '') <> r.script
   OR (q.ID = 29893 AND (q.ItemDrop1 <> 0 OR q.ItemDropQuantity1 <> 0 OR q.ItemDrop2 <> 76128 OR q.ItemDropQuantity2 <> 1))
   OR q.StartItem <> r.item OR COALESCE(a.ProvidedItemCount, 0) <> (r.item <> 0)
   OR COALESCE(a.SourceSpellID, 0) <> 0 OR q.RewardNextQuest <> r.followup OR q.RewardSpell <> r.reward_spell
   OR (r.starter > 0 AND NOT EXISTS (SELECT 1 FROM creature_queststarter WHERE quest = r.id AND id = r.starter))
   OR (r.starter < 0 AND NOT EXISTS (SELECT 1 FROM gameobject_queststarter WHERE quest = r.id AND id = -r.starter))
   OR (r.ender > 0 AND NOT EXISTS (SELECT 1 FROM creature_questender WHERE quest = r.id AND id = r.ender))
   OR (r.ender < 0 AND NOT EXISTS (SELECT 1 FROM gameobject_questender WHERE quest = r.id AND id = -r.ender))
   OR COALESCE(o.signature, '') <> r.objectives;

-- Both the personal guide and the permanent quest giver can continue the garden visit.
SELECT 'Missing Dreamer''s Pavilion handoff' AS problem, 31130 AS id
WHERE NOT EXISTS (SELECT 1 FROM creature_questender WHERE id = 61218 AND quest = 31130)
   OR (SELECT COUNT(*) FROM creature_queststarter WHERE id = 61218 AND quest IN (29891, 29892, 29893)) <> 3
   OR (SELECT COUNT(DISTINCT quest_start) FROM spell_area
       WHERE spell = 123331 AND area = 5940 AND aura_spell = 0 AND racemask = 0 AND gender = 2
         AND ((quest_start = 31130 AND quest_start_status = 8 AND quest_end = 0 AND flags = 1)
           OR (quest_start = 0 AND quest_end = 31130 AND quest_end_status = 66 AND flags = 0))) <> 2
   OR (SELECT COUNT(DISTINCT ConditionTypeOrReference) FROM conditions
       WHERE SourceTypeOrReferenceId = 26 AND SourceGroup = 922 AND SourceEntry = 5785 AND ElseGroup = 0
         AND (ConditionTypeOrReference, ConditionValue1, ConditionValue2, NegativeCondition) IN
             ((47, 31130, 66, 0), (1, 123331, 1, 1))) <> 2;

-- The player can choose exactly one destination from each Special Duty Assignment.
WITH assignments (id, choice_id, cataclysm, pandaria, warboard) AS
(
    SELECT 49864, 356, 49865, 49866, 49556
    UNION ALL SELECT 49846, 354, 49851, 49852, 49538
)
SELECT 'Special Duty Assignment choice mismatch' AS problem, a.id
FROM assignments a
LEFT JOIN playerchoice p ON p.ChoiceId = a.choice_id
WHERE p.ChoiceId IS NULL OR COALESCE((SELECT GROUP_CONCAT(ResponseId ORDER BY `Index`) FROM playerchoice_response
    WHERE ChoiceId = a.choice_id), '') <> CONCAT_WS(',', a.cataclysm, a.pandaria)
   OR NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId = 19 AND SourceEntry = a.warboard
        AND ConditionTypeOrReference = 47 AND ConditionValue1 = a.id AND ConditionValue2 = 10 AND NegativeCondition = 1);

-- Decks and the two arrival scenes. The Horde terrain disappears when 31769 is complete or rewarded.
WITH terrains (map_id, terrain_id, phase_id, entry) AS
(
    SELECT 0, 1066, 810, 66292
    UNION ALL SELECT 1, 1074, 811, 55054
    UNION ALL SELECT 870, 971, 814, 66292
    UNION ALL SELECT 870, 1076, 967, 55135
)
SELECT 'Missing airship or terrain' AS problem, t.map_id, t.terrain_id
FROM terrains t
LEFT JOIN terrain_swap_defaults d ON d.MapId = t.map_id AND d.TerrainSwapMap = t.terrain_id
WHERE d.MapId IS NULL OR NOT EXISTS (SELECT 1 FROM creature WHERE map = t.map_id AND id = t.entry
       AND PhaseId = t.phase_id AND terrainSwapMap = t.terrain_id)
   OR NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId = 25 AND SourceEntry = t.terrain_id);

WITH layers (source_type, source_group, source_entry) AS
(
    SELECT 25, 0, 1076
    UNION ALL SELECT 26, 967, 5785
)
SELECT 'Missing crash phase transition' AS problem, l.source_type
FROM layers l LEFT JOIN conditions c
  ON c.SourceTypeOrReferenceId = l.source_type AND c.SourceGroup = l.source_group AND c.SourceEntry = l.source_entry
 AND c.ConditionTypeOrReference = 47 AND c.ConditionValue1 = 31769 AND c.ConditionValue2 = 66 AND c.NegativeCondition = 1
WHERE c.SourceEntry IS NULL;

-- The Serpent's Heart is intact during the reports and the flight to Dawn's Blossom.
WITH battle (quest, status_mask) AS
(
    SELECT 30485, 66
    UNION ALL SELECT 31362, 66
    UNION ALL SELECT 31303, 74
)
SELECT 'Missing intact Serpent''s Heart terrain or condition' AS problem, b.quest
FROM battle b LEFT JOIN conditions c ON c.SourceTypeOrReferenceId = 25 AND c.SourceEntry = 972
    AND c.SourceGroup = 0 AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 47
    AND c.ConditionValue1 = b.quest AND c.ConditionValue2 = b.status_mask AND c.NegativeCondition = 1
WHERE c.SourceEntry IS NULL OR NOT EXISTS (SELECT 1 FROM terrain_swap_defaults WHERE MapId = 870 AND TerrainSwapMap = 972);

-- Thunder Hold uses base terrain after the crash. Terrain 972 lies well to the south.
SELECT 'Incorrect Thunder Hold terrain' AS problem, 'creature' AS object_type, guid
FROM creature
WHERE map = 870 AND (guid BETWEEN 465393 AND 465500 OR guid BETWEEN 468100 AND 468106) AND terrainSwapMap <> -1
UNION ALL
SELECT 'Incorrect Thunder Hold terrain', 'gameobject', guid
FROM gameobject
WHERE map = 870 AND guid BETWEEN 304121 AND 304125 AND terrainSwapMap <> -1
UNION ALL
SELECT 'Incorrect Thunder Hold terrain', 'condition', SourceEntry
FROM conditions
WHERE SourceTypeOrReferenceId = 25 AND SourceEntry = 972 AND ConditionTypeOrReference = 47 AND ConditionValue1 = 31765;

-- Static NPCs must give way to the client actors at both beachheads.
WITH roof (phase_id, gates) AS
(
    SELECT 827, 3
    UNION ALL SELECT 833, 1
    UNION ALL SELECT 834, 4
    UNION ALL SELECT 974, 3
)
SELECT 'Missing beachhead scene conditions' AS problem, r.phase_id
FROM roof r LEFT JOIN conditions c
  ON c.SourceTypeOrReferenceId = 26 AND c.SourceGroup = r.phase_id AND c.SourceEntry = 5785
 AND c.ScriptName = 'condition_jade_beachhead' AND c.ConditionTypeOrReference = 6
 AND c.ConditionValue1 = IF(r.phase_id = 827, 469, 67)
GROUP BY r.phase_id, r.gates
HAVING COUNT(DISTINCT c.ElseGroup) <> r.gates;

WITH roof (guid, entry, phase_id) AS
(
    SELECT 465459, 66283, 833
    UNION ALL SELECT 465460, 66656, 834
    UNION ALL SELECT 465461, 66657, 974
    UNION ALL SELECT 468100, 64868, 833
)
SELECT 'Missing or misplaced rooftop NPC' AS problem, r.entry
FROM roof r LEFT JOIN creature c ON c.guid = r.guid AND c.id = r.entry
WHERE c.guid IS NULL OR c.PhaseId <> r.phase_id OR c.map <> 870 OR (r.entry = 64868 AND c.ScriptName <> 'npc_jade_dubs');

-- Package IDs in the 7.3.5 client.
WITH scenes (id, flags, package_id, script) AS
(
    SELECT 35, 25, 186, 'scene_jade_dream_brew'
    UNION ALL SELECT 87, 11, 228, 'scene_pandaria_arrival'
    UNION ALL SELECT 91, 1, 241, 'scene_jade_beachhead'
    UNION ALL SELECT 94, 11, 248, 'scene_pandaria_arrival'
    UNION ALL SELECT 96, 11, 251, 'scene_jade_beachhead'
    UNION ALL SELECT 101, 11, 254, 'scene_jade_beachhead'
    UNION ALL SELECT 106, 1, 147, 'scene_jade_stay_a_while'
    UNION ALL SELECT 109, 1, 263, 'scene_jade_anduin_vision'
)
SELECT 'Incorrect scene binding' AS problem, s.id, s.script
FROM scenes s LEFT JOIN scene_template t ON t.SceneId = s.id
WHERE t.SceneId IS NULL OR t.Flags <> s.flags OR t.ScriptPackageID <> s.package_id OR t.ScriptName <> s.script;

-- These vehicles and actors supply the quest action bars or carry a quest passenger.
WITH vehicles (entry, vehicle_id, script) AS
(
    SELECT 55286, 1768, 'npc_jade_sully_report'
    UNION ALL SELECT 55335, 1773, 'npc_jade_rell_report'
    UNION ALL SELECT 55371, 1774, 'npc_jade_hut_report'
    UNION ALL SELECT 55387, 1767, 'npc_jade_escapee'
    UNION ALL SELECT 55405, 1777, 'npc_jade_sniper_report'
    UNION ALL SELECT 55671, 1793, 'npc_jade_hut_report'
    UNION ALL SELECT 55676, 1801, 'npc_jade_acid_rain'
    UNION ALL SELECT 55680, 1796, 'npc_jade_kiryn_report'
    UNION ALL SELECT 55686, 1799, 'npc_jade_riko_rescue'
    UNION ALL SELECT 55702, 1803, 'npc_jade_sniper_report'
    UNION ALL SELECT 56183, 1839, 'npc_jade_engorged_crocolisk'
    UNION ALL SELECT 56268, 1851, 'npc_jade_meditation'
    UNION ALL SELECT 56521, 1895, 'npc_jade_outhouse'
    UNION ALL SELECT 56570, 1878, 'npc_jade_skat_shooting'
    UNION ALL SELECT 65843, 2445, 'npc_jade_strongarm_gyrocopter'
    UNION ALL SELECT 65882, 2449, 'npc_jade_strongarm_mechanic'
    UNION ALL SELECT 66183, 2455, 'npc_jade_gunner'
    UNION ALL SELECT 66299, 2459, 'npc_jade_gunner'
)
SELECT 'Missing vehicle or AI binding' AS problem, v.entry, v.script
FROM vehicles v LEFT JOIN creature_template t ON t.entry = v.entry
WHERE t.entry IS NULL OR t.VehicleId <> v.vehicle_id OR t.ScriptName <> v.script;

-- The parachute and the rope receive their vehicle kits when summoned.
WITH actors (entry, script, invisible) AS
(
    SELECT 66578, 'npc_jade_descent', 0
    UNION ALL SELECT 66640, 'npc_jade_descent', 1
    UNION ALL SELECT 60286, 'npc_jade_deep_corruption', 1
    UNION ALL SELECT 56509, NULL, 1
    UNION ALL SELECT 62536, NULL, 1
    UNION ALL SELECT 66688, NULL, 1
    UNION ALL SELECT 66795, NULL, 1
    UNION ALL SELECT 66916, NULL, 1
)
SELECT 'Missing script or invisible trigger model' AS problem, d.entry
FROM actors d LEFT JOIN creature_template t ON t.entry = d.entry
WHERE t.entry IS NULL OR (d.script IS NOT NULL AND t.ScriptName <> d.script) OR ((t.flags_extra & 128) <> 0) <> d.invisible;

SELECT 'Missing rope anchor condition' AS problem, 130970 AS spell
WHERE NOT EXISTS (
    SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId = 13 AND SourceEntry = 130970 AND SourceGroup = 1
    AND ConditionTypeOrReference = 31 AND ConditionValue1 = 3 AND ConditionValue2 = 40789 AND NegativeCondition = 0
);

SELECT 'Missing Jade Forest spirit healers' AS problem, COUNT(*) AS healers
FROM creature
WHERE id = 6491 AND map = 870 AND FIND_IN_SET('0', spawnDifficulties)
    AND guid IN (456312,456313,456323,456324,456328,456330,456339,456342,456346,456348,456351,456356,456357,456359,456361,456386)
HAVING COUNT(*) <> 16;

SELECT 'Missing Ga''trul demonic circle' AS problem, 215394 AS entry
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE guid = 305160 AND id = 215394 AND map = 870 AND PhaseID = 826);

-- The gunner approaches the two powder piles on the east side of the ship.
SELECT 'Stygian Scar missing or misaligned' AS problem, 215562 AS entry
WHERE NOT EXISTS (
    SELECT 1 FROM gameobject WHERE guid = 304069 AND id = 215562 AND map = 870 AND PhaseID = 816
    AND ABS(position_x + 979) < 0.1 AND ABS(position_y + 1471) < 0.1 AND ABS(position_z + 3.05) < 0.1
    AND ABS(orientation) < 0.01 AND ABS(rotation2) < 0.01 AND ABS(rotation3 - 1) < 0.01
);

-- The vehicle alone is insufficient if its passenger cannot use the quest spells.
WITH actions (entry, slot1, slot2, slot3, slot4) AS
(
    SELECT 55286, 104005, 0, 0, 0
    UNION ALL SELECT 55335, 103693, 103695, 103696, 0
    UNION ALL SELECT 55676, 104463, 104527, 0, 0
    UNION ALL SELECT 55680, 104380, 0, 0, 0
    UNION ALL SELECT 55686, 0, 0, 104718, 104717
    UNION ALL SELECT 56268, 105114, 105115, 0, 0
    UNION ALL SELECT 56570, 106323, 0, 0, 0
    UNION ALL SELECT 66183, 130163, 0, 0, 0
    UNION ALL SELECT 66299, 130396, 0, 0, 0
)
SELECT 'Incorrect vehicle action bar' AS problem, a.entry
FROM actions a LEFT JOIN creature_template t ON t.entry = a.entry
WHERE t.entry IS NULL OR t.spell1 <> a.slot1 OR t.spell2 <> a.slot2 OR t.spell3 <> a.slot3 OR t.spell4 <> a.slot4;

-- Spell bindings include the two assignment rewards, combat vehicles and quest items.
WITH spells (spell, script) AS
(
    SELECT 103864, 'spell_jade_bamboo_key'
    UNION ALL SELECT 104380, 'spell_jade_kiryn_smoke_bomb'
    UNION ALL SELECT 104464, 'spell_jade_poisoned_star'
    UNION ALL SELECT 104527, 'spell_jade_poison_blossom'
    UNION ALL SELECT 104529, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104530, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104531, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104532, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104533, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104535, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104536, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104538, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104539, 'spell_jade_blossom_destination'
    UNION ALL SELECT 104541, 'spell_jade_poisoned_star'
    UNION ALL SELECT 104717, 'spell_jade_riko_attack'
    UNION ALL SELECT 104718, 'spell_jade_riko_attack'
    UNION ALL SELECT 105382, 'spell_jade_collect_trout'
    UNION ALL SELECT 105759, 'spell_jade_shear_wings'
    UNION ALL SELECT 105781, 'spell_jade_gathering_mist'
    UNION ALL SELECT 105960, 'spell_jade_instant_messaging'
    UNION ALL SELECT 105971, 'spell_jade_signal_camera'
    UNION ALL SELECT 106003, 'spell_jade_boom_bait'
    UNION ALL SELECT 106057, 'spell_jade_summon_slicky'
    UNION ALL SELECT 106077, 'spell_jade_summon_anduin'
    UNION ALL SELECT 106188, 'spell_jade_near_nazgrim'
    UNION ALL SELECT 106243, 'spell_jade_nazgrim_grog'
    UNION ALL SELECT 106321, 'spell_jade_skat_shooting'
    UNION ALL SELECT 106323, 'spell_jade_throw_methane'
    UNION ALL SELECT 106387, 'spell_jade_fish_event'
    UNION ALL SELECT 106416, 'spell_jade_methane_cloud'
    UNION ALL SELECT 106565, 'spell_jade_training'
    UNION ALL SELECT 106783, 'spell_jade_training'
    UNION ALL SELECT 114143, 'spell_jade_banana_barrage'
    UNION ALL SELECT 116506, 'spell_jade_fight_for_your_life'
    UNION ALL SELECT 122816, 'spell_jade_rocket_jumpers'
    UNION ALL SELECT 123303, 'spell_jade_cho_activity'
    UNION ALL SELECT 123303, 'spell_jade_cho_errand'
    UNION ALL SELECT 123331, 'spell_jade_summon_cho'
    UNION ALL SELECT 123346, 'spell_jade_cho_activity'
    UNION ALL SELECT 123346, 'spell_jade_cho_errand'
    UNION ALL SELECT 123371, 'spell_jade_cho_activity'
    UNION ALL SELECT 123544, 'spell_jade_monolith'
    UNION ALL SELECT 123589, 'spell_jade_monolith'
    UNION ALL SELECT 123590, 'spell_jade_monolith'
    UNION ALL SELECT 123623, 'spell_jade_stones_read'
    UNION ALL SELECT 123732, 'spell_jade_incense_bundle'
    UNION ALL SELECT 123759, 'spell_jade_family_tree'
    UNION ALL SELECT 123923, 'spell_jade_cho_activity'
    UNION ALL SELECT 123924, 'spell_jade_cho_activity'
    UNION ALL SELECT 123945, 'spell_jade_cho_activity'
    UNION ALL SELECT 123945, 'spell_jade_cho_errand'
    UNION ALL SELECT 123984, 'spell_jade_forest_hozen'
    UNION ALL SELECT 124001, 'spell_jade_hozen_slayer'
    UNION ALL SELECT 124390, 'spell_jade_scent_of_blood'
    UNION ALL SELECT 129586, 'spell_jade_fireworks_launcher'
    UNION ALL SELECT 130162, 'spell_jade_bombardment'
    UNION ALL SELECT 130373, 'spell_jade_call_airstrike'
    UNION ALL SELECT 130396, 'spell_jade_bombardment'
    UNION ALL SELECT 130415, 'spell_jade_signal_flare'
    UNION ALL SELECT 130469, 'spell_jade_signal_flare'
    UNION ALL SELECT 130546, 'spell_jade_signal_flare'
    UNION ALL SELECT 130871, 'spell_jade_signal_flare'
    UNION ALL SELECT 259058, 'spell_pandaria_assignment'
    UNION ALL SELECT 259080, 'spell_pandaria_assignment'
)
SELECT 'Missing quest spell script' AS problem, x.spell, x.script
FROM spells x LEFT JOIN spell_script_names s ON s.spell_id = x.spell AND s.ScriptName = x.script
WHERE s.spell_id IS NULL;

-- Spawn-specific handlers take precedence over the template when interacting with an object.
WITH objects (entry, script) AS
(
    SELECT 209615, 'go_jade_witch_sign'
    UNION ALL SELECT 209621, 'go_jade_sniper_rifle'
    UNION ALL SELECT 209691, 'go_jade_sniper_rifle'
    UNION ALL SELECT 209847, 'go_jade_dream_brew'
    UNION ALL SELECT 209885, 'go_jade_sacred_waters'
    UNION ALL SELECT 209888, 'go_jade_sacred_waters'
    UNION ALL SELECT 209889, 'go_jade_sacred_waters'
    UNION ALL SELECT 209890, 'go_jade_sacred_waters'
    UNION ALL SELECT 211659, 'go_jade_cho_garden'
    UNION ALL SELECT 211661, 'go_jade_cho_garden'
    UNION ALL SELECT 212182, 'go_jade_statue'
    UNION ALL SELECT 212183, 'go_jade_statue'
    UNION ALL SELECT 212184, 'go_jade_statue'
    UNION ALL SELECT 212186, 'go_jade_statue'
    UNION ALL SELECT 212900, 'go_jade_chos_teapot'
    UNION ALL SELECT 213191, 'go_jade_cho_garden'
    UNION ALL SELECT 213754, 'go_jade_potent_dream_brew'
    UNION ALL SELECT 215133, 'go_jade_applebloom_cider'
    UNION ALL SELECT 215134, 'go_jade_applebloom_cider'
    UNION ALL SELECT 215682, 'go_jade_disembark'
    UNION ALL SELECT 215689, 'go_jade_disembark'
    UNION ALL SELECT 215695, 'go_jade_honeybrew'
)
SELECT 'Missing quest object or script' AS problem, a.entry, a.script
FROM objects a
WHERE NOT EXISTS (SELECT 1 FROM gameobject g JOIN gameobject_template t ON t.entry = g.id
                  WHERE g.map = 870 AND g.id = a.entry AND COALESCE(NULLIF(g.ScriptName, ''), t.ScriptName) = a.script);

-- The small groups of candles and incense surround the seat at the red pagoda.
WITH pagoda (entry, expected) AS
(
    SELECT 209850, 3
    UNION ALL SELECT 209851, 3
    UNION ALL SELECT 209852, 3
    UNION ALL SELECT 209853, 4
)
SELECT 'Incorrect meditation objects' AS problem, p.entry
FROM pagoda p LEFT JOIN gameobject g ON g.id = p.entry AND g.map = 870 AND g.PhaseId = 0
    AND g.position_x BETWEEN -626 AND -621 AND g.position_y BETWEEN -2361 AND -2356
    AND g.position_z BETWEEN 22.8 AND 22.9
GROUP BY p.entry, p.expected
HAVING COUNT(g.guid) <> p.expected;

-- The 7.3.5 item record for Song of the Vale (79875) points to page 4418.
SELECT 'Missing Song of the Vale text' AS problem, 79875 AS item
WHERE NOT EXISTS (SELECT 1 FROM page_text WHERE ID = 4418 AND TRIM(Text) <> '');

-- Loot required for the wreck, Pearlfin, the Amberfly Bog and the northern quest hubs.
WITH drops (entry, item) AS
(
    SELECT 54558, 76107
    UNION ALL SELECT 54558, 81195
    UNION ALL SELECT 55110, 79807
    UNION ALL SELECT 55110, 79808
    UNION ALL SELECT 55110, 79809
    UNION ALL SELECT 55110, 79810
    UNION ALL SELECT 55193, 74260
    UNION ALL SELECT 55470, 74160
    UNION ALL SELECT 55470, 74161
    UNION ALL SELECT 55470, 74162
    UNION ALL SELECT 55470, 74163
    UNION ALL SELECT 55610, 74621
    UNION ALL SELECT 56183, 75202
    UNION ALL SELECT 56283, 76173
    UNION ALL SELECT 56310, 76129
    UNION ALL SELECT 56396, 76225
    UNION ALL SELECT 56447, 76420
    UNION ALL SELECT 59037, 79753
    UNION ALL SELECT 59084, 73368
    UNION ALL SELECT 61562, 74260
    UNION ALL SELECT 62930, 74623
    UNION ALL SELECT 63764, 85784
    UNION ALL SELECT 63782, 85784
    UNION ALL SELECT 63809, 85783
    UNION ALL SELECT 66148, 89603
    UNION ALL SELECT 66917, 74160
    UNION ALL SELECT 66917, 74161
    UNION ALL SELECT 66917, 74162
    UNION ALL SELECT 66917, 74163
)
SELECT 'Missing quest loot' AS problem, d.entry, d.item
FROM drops d LEFT JOIN creature_template t ON t.entry = d.entry
LEFT JOIN creature_loot_template l ON l.Entry = t.lootid AND l.Item = d.item AND l.Chance > 0
WHERE l.Entry IS NULL;

WITH chests (entry, item) AS
(
    SELECT 214962, 89163
    UNION ALL SELECT 209595, 74033
    UNION ALL SELECT 209582, 79875
    UNION ALL SELECT 209903, 76333
)
SELECT 'Missing quest chest or contents' AS problem, c.entry, c.item
FROM chests c LEFT JOIN gameobject_template t ON t.entry = c.entry AND t.type = 3
LEFT JOIN gameobject_loot_template l ON l.Entry = t.Data1 AND l.Item = c.item AND l.Chance > 0
WHERE l.Entry IS NULL OR NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 870 AND id = c.entry);

-- Vendors and trainers at the two landing sites.
WITH supplies (entry, item_count) AS
(
    SELECT 55180, 5
    UNION ALL SELECT 64596, 2
    UNION ALL SELECT 66219, 9
    UNION ALL SELECT 66223, 7
    UNION ALL SELECT 66230, 1
    UNION ALL SELECT 66236, 16
    UNION ALL SELECT 66238, 5
)
SELECT 'Missing village vendor or stock' AS problem, s.entry
FROM supplies s LEFT JOIN creature_template t ON t.entry = s.entry
WHERE COALESCE(t.npcflag & 128, 0) = 0
   OR (SELECT COUNT(DISTINCT item) FROM npc_vendor WHERE entry = s.entry AND type = 1 AND ExtendedCost = 0) < s.item_count;

WITH professions (entry, trainer_id) AS
(
    SELECT 54614, 160
    UNION ALL SELECT 56227, 160
    UNION ALL SELECT 55180, 196
    UNION ALL SELECT 55522, 91
    UNION ALL SELECT 55523, 133
)
SELECT 'Missing profession trainer or gossip option' AS problem, p.entry, p.trainer_id
FROM professions p LEFT JOIN creature_template t ON t.entry = p.entry
LEFT JOIN creature_default_trainer d ON d.CreatureId = t.entry AND d.TrainerId = p.trainer_id
LEFT JOIN trainer r ON r.Id = d.TrainerId
LEFT JOIN gossip_menu_option o ON o.MenuId = t.gossip_menu_id AND o.OptionIndex = 3 AND o.OptionType = 5
LEFT JOIN gossip_menu_option_trainer g ON g.MenuId = o.MenuId AND g.OptionIndex = o.OptionIndex AND g.TrainerId = r.Id
WHERE COALESCE(t.npcflag & 16, 0) = 0 OR g.TrainerId IS NULL
   OR NOT EXISTS (SELECT 1 FROM trainer_spell WHERE TrainerId = p.trainer_id);

-- The closed outhouse hides a goblin placed at its centre. Check the idle station
-- as well as the spell that moves the player to the other side of the table.
SELECT 'Unreachable or missing Doonamite station' AS problem, s.ID
FROM (SELECT 106321 AS ID) s
LEFT JOIN creature c ON c.guid = 468070 AND c.id = 56525 AND c.map = 870 AND c.PhaseId = 965
LEFT JOIN gameobject g ON g.guid = 305150 AND g.id = 209906 AND g.map = 870 AND g.PhaseId = 965
LEFT JOIN spell_target_position p ON p.ID = s.ID AND p.EffectIndex = 0 AND p.MapID = 870
WHERE c.guid IS NULL OR g.guid IS NULL OR p.ID IS NULL
   OR POW(c.position_x - g.position_x, 2) + POW(c.position_y - g.position_y, 2) < 4
   OR POW(c.position_x - p.PositionX, 2) + POW(c.position_y - p.PositionY, 2) + POW(c.position_z - p.PositionZ, 2) > 64;
