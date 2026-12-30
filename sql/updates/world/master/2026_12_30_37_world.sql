-- Alliance Battleship. The moving deck needs the transport and no-despawn
-- flags as well as the WMO flag. Leave the harbor ship and the wreck static.
UPDATE `gameobject_template_addon` SET `flags` = `flags` | 40 WHERE `entry` = 251513;
