-- At Dai-Lo Farmstead, returning the mallet unlocks the gong. Jojo's
-- planks and the gong are both required before asking Shu to wake Wugou.
UPDATE `quest_template_addon` SET `ExclusiveGroup`=0 WHERE `ID`=29768;
UPDATE `quest_template_addon` SET `NextQuestID`=29774, `ExclusiveGroup`=-29771 WHERE `ID` IN (29771,29772);
