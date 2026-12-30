-- A template actor can also use the talking head for ordinary speech.
-- SpeechType alone does not distinguish those lines from in-world dialogue.
-- Match the speaker's model to the corresponding 7.3.5 UiCamera (type 9).
UPDATE `conversation_line_template` SET `UiCameraID`=606 WHERE `Id` IN (8013,8021); -- Lady Sylvanas Windrunner
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (2550,8012,8014); -- King Varian Wrynn
UPDATE `conversation_line_template` SET `UiCameraID`=611 WHERE `Id` IN (2370,2372,2375,2551,3821); -- Lady Jaina Proudmoore
UPDATE `conversation_line_template` SET `UiCameraID`=613 WHERE `Id` IN (2548,3822); -- Gelbin Mekkatorque
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (2371,2373,2374,2376,2549,3762); -- Genn Greymane
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` = 3813; -- Highlord Tirion Fordring
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` = 3761; -- Argent Dawnbringer
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (1853,1904,3947); -- Genn Greymane
UPDATE `conversation_line_template` SET `UiCameraID`=99 WHERE `Id` = 6497; -- Jace Darkweaver
UPDATE `conversation_line_template` SET `UiCameraID`=84 WHERE `Id` IN (2290,2293,2295,2297); -- Captain Angelica
UPDATE `conversation_line_template` SET `UiCameraID`=99 WHERE `Id` IN (2291,2294,2296); -- First Mate Tidesong
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (2455,2456,2457,8171,8172,8173); -- Archmage Khadgar
UPDATE `conversation_line_template` SET `UiCameraID`=611 WHERE `Id` IN (2470,2476,2479,2481,2485,2491,2501); -- Lady Jaina Proudmoore
UPDATE `conversation_line_template` SET `UiCameraID`=84 WHERE `Id` IN (2643,2645,2650); -- Princess Tess Greymane
UPDATE `conversation_line_template` SET `UiCameraID`=84 WHERE `Id` IN (2644,2651,6470); -- Commander Lorna Crowley
UPDATE `conversation_line_template` SET `UiCameraID`=627 WHERE `Id` = 5878; -- Inquisitor Ha'zaduum
UPDATE `conversation_line_template` SET `UiCameraID`=598 WHERE `Id` IN (5892,5987); -- Echo of Algalon
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (8433,8434); -- Emissary Auldbridge
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (8407,8409,8413,8609,8610); -- Archmage Khadgar
UPDATE `conversation_line_template` SET `UiCameraID`=84 WHERE `Id` IN (8411,8415); -- Archmage Modera
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (8408,8412,8414,8417); -- Alodi
