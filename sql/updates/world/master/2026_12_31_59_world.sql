-- Jade Forest - remove invalid turn-in casts that ObjectMgr discards on load.
-- None of these spells exist in the 7.3.5 spell tables. Match the original
-- quest and spell together so replacement casts are unaffected.
UPDATE `quest_template` SET `RewardSpell`=0 WHERE (`ID`,`RewardSpell`) IN
((29759,81040),(29804,81040),(29827,81040),(29879,81040),(29894,81040),
 (29904,81040),(29941,81040),(31733,81040),(31765,81040),
 (29553,103632),(29887,103634),(29883,113342),(29885,113342),
 (29891,113625),(29892,113625),(29893,113625),(29905,113892),(29906,113892),
 (29555,114032),(30069,119486),(31739,130241),(29552,130915));

-- Hue uses the second slot for the knife. The empty first slot had a count.
UPDATE `quest_template` SET `ItemDropQuantity1`=0
WHERE `ID`=29893 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=1 AND `ItemDrop2`=76128 AND `ItemDropQuantity2`=1;
