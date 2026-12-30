-- Use the 7.3.5 Talking Head cameras (UiCamera type 9) for SpeechType 1
-- in ConversationLine. The other lines play over their speakers in the world.
UPDATE `conversation_line_template` SET `UiCameraID`=254 WHERE `Id` IN (2356,2358,2361,2368,2369,2574,5982); -- Dread Commander Arganoth
UPDATE `conversation_line_template` SET `UiCameraID`=606 WHERE `Id` IN (7966,8002,8003,8006,8010,8033); -- Sylvanas Windrunner
UPDATE `conversation_line_template` SET `UiCameraID`=587 WHERE `Id` = 7967; -- Thrall
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (2552,3746,3747,3748,3805,8001,8004,8005,8009,8011,8032); -- Varian Wrynn
UPDATE `conversation_line_template` SET `UiCameraID`=611 WHERE `Id` IN (2351,2353,2360,2380,2553,2573,3763,3828,8008); -- Jaina Proudmoore
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` IN (2352,2354,2357,2359,2367,2381); -- Genn Greymane
UPDATE `conversation_line_template` SET `UiCameraID`=616 WHERE `Id` IN (3804,3826,8034); -- Gul'dan
UPDATE `conversation_line_template` SET `UiCameraID`=82 WHERE `Id` = 7293; -- Echo of Medivh
UPDATE `conversation_line_template` SET `UiCameraID`=593 WHERE `Id` IN (7271,7296,7330); -- Thar'zul
UPDATE `conversation_line_template` SET `UiCameraID`=90 WHERE `Id` = 5871; -- Magni Bronzebeard
UPDATE `conversation_line_template` SET `UiCameraID`=627 WHERE `Id` = 5870; -- Inquisitor Ha'zaduum
