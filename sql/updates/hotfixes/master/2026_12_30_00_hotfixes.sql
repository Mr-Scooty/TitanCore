-- 7.3.5 has Item records for both quest items and ItemEffect 31671
-- for the crystal, but the corresponding ItemSparse records are absent.
DELETE FROM `item_sparse` WHERE `ID` IN (132251,141411);
INSERT INTO `item_sparse` (`ID`,`AllowableRace`,`Display`,`Description`,`Flags1`,`Flags2`,`PriceRandomValue`,`PriceVariance`,`VendorStackCount`,`Stackable`,`AllowableClass`,`ItemLevel`,`OverallQualityID`,`Bonding`,`StatModifierBonusStat1`,`StatModifierBonusStat2`,`StatModifierBonusStat3`,`StatModifierBonusStat4`,`StatModifierBonusStat5`,`StatModifierBonusStat6`,`StatModifierBonusStat7`,`StatModifierBonusStat8`,`StatModifierBonusStat9`,`StatModifierBonusStat10`) VALUES
(132251,-1,'Letter to Anduin','To my pride and joy, my son, Anduin.',0,8192,1,1,1,1,-1,1,1,1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1),
(141411,-1,'Translocation Anomaly Neutralization Crystal','Neutralizes residual energy left by teleportation. Overuse may tear the fabric of reality.',67584,8192,1,1,1,1,-1,1,2,4,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1);

-- Advertise the sparse rows to clients with a cached negative lookup.
DELETE FROM `hotfix_data` WHERE `TableHash`=2442913102 AND `RecordId` IN (132251,141411);
INSERT INTO `hotfix_data` (`Id`,`TableHash`,`RecordId`,`Deleted`) VALUES
(132251,2442913102,132251,0),
(141411,2442913102,141411,0);
