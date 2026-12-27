-- Light's Point. The mine car belongs to the first chapter.
UPDATE `gameobject` SET `PhaseId`=169 WHERE `map`=609 AND `id`=190767 AND `PhaseId`=0 AND `PhaseGroup`=0;
UPDATE `creature_template` SET `ScriptName`='npc_lights_point_cannon' WHERE `entry`=28833;
