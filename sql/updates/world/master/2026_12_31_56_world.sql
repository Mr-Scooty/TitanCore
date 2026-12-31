-- Jade Forest - keep Rivett visible between the outhouse and the bomb table
-- The idle spawn intersects the closed outhouse on the 7.3.5 client.
UPDATE `creature` SET `position_x`=1369.23,`position_y`=-569.81,`position_z`=339.23,`orientation`=3.89792
WHERE `guid`=468070 AND `id`=56525 AND `map`=870;

-- Seat 10515 uses CameraMode 270, overlooking the lanes below Grookin Hill.
-- Seat 10547 points at a different part of the map, regardless of the vehicle's facing.
UPDATE `creature_template` SET `VehicleId`=1878 WHERE `entry`=56570;
