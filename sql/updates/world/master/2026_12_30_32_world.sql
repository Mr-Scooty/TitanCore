-- Angelica, Tidesong and one deck hand survive the wreck and fight the fires.
UPDATE `creature` SET `ScriptName`='npc_broken_shore_crew'
WHERE `map`=1460 AND (`guid`,`id`) IN ((460583,101084),(460584,101086),(460585,108921));
