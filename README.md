# TitanCore

## Introduction
TitanCore is an open-source game server application and framework designed for hosting massively multiplayer online role-playing games (MMORPGs), and it is based on the popular MMORPG, World of Warcraft (WoW) and seeks to recreate the gameplay experience of the final patch (7.3.5) of the Legion expansion.

The project is a fork of [TrinityCore](https://github.com/TrinityCore/TrinityCore).

## Status
**Pre-alpha**

Expect instability and incomplete content.

For setup and the Alliance quest route, see the [Legion introduction and Broken Shore guide](doc/Legion-Introduction.md).

## “World server is down” on Wine or Proton

If the Legion 7.3.5 client stalls on **Enter World** or returns to character selection with **World server is down**, try disabling the login screen’s legacy news feed. This can happen on the first login or after using **Log Out**.

Close the game completely. In the game directory, open `WTF/Config.wtf` and add the following line or replace the existing `serverAlert` line.

```text
SET serverAlert "0"
```

Save the file and relaunch the game. Enter the world, select **Log Out**, then enter again to verify the fix. No server restart is needed. To restore the news feed, close the game and remove the line.

Tested with client build 26972 on Fedora 45 using Wine 11.23 Staging. Native Windows testing is pending.
