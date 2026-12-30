-- The command ships are airborne Legion attackers. Their existing
-- non-selectable and immunity flags keep them out of ground combat.
UPDATE `creature_template` SET `faction`=2780,`minlevel`=100,`maxlevel`=100 WHERE `entry`=101103;
