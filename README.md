# Rocket Crowbar Reforged (rcreforged)

A multiplayer mod for Half-Life (GoldSrc), alpha 0.3.092, for Windows and Linux, with bots.

The game code is based on the Half-Life SDK (Valve), reworked by [Half-Life Refactored](https://github.com/urgorri/halflife-refactored).

## The idea

A deathmatch on Half-Life maps where every weapon has two attacks and one player at a time holds the **PowerUp**.

- With the PowerUp, both attacks of any weapon become much stronger and stranger: a rocket on the crowbar, a thunderstorm from the Gauss, a guided nuclear rocket from the Egon, and so on.
- Every PowerUp attack spends energy. When the energy runs out, the PowerUp passes to another random player.
- Kill the holder and you take the PowerUp with the energy they had left. If everyone else dies, the last survivor gets it.
- Energy cells lie on the map. All players are equal: nobody keeps the PowerUp for free.
- Bots (RCBot) fill the match. They learn the maps themselves: waypoints are created by the bots during play.
- The F4 window sets the difficulty, which changes the attack costs and the aim assistance.

All weapons and attacks are listed in [WEAPONS.md](WEAPONS.md).

## Download and install

Download the archive from the Releases tab, extract it into your Half-Life folder (next to `hl.exe` or `hl.sh`) and launch with the parameter `-game rcreforged`.

Or use the one-line installer.

Windows (`cmd`, Windows 10 or newer, Half-Life installed):

```
curl -L -o "%TEMP%\rcr-install.bat" https://raw.githubusercontent.com/TAPOKSYS/rocket-crowbar-reforged/main/install-win.bat && "%TEMP%\rcr-install.bat"
```

Linux (terminal, Half-Life installed in Steam):

```
curl -fsSL https://raw.githubusercontent.com/TAPOKSYS/rocket-crowbar-reforged/main/install-linux.sh | bash
```

The installer finds Half-Life and installs either the ready build or a build from source. Launch parameters on Linux: `-game rcreforged -gl -novid`.

## Starting a server

From the game (Windows and Linux): launch with `-game rcreforged`, choose Create Server, pick a map and start. The host is the admin, so the F4 window works. The number of bots is set in `rcreforged/server.cfg` (`rcbot_bots`).

Dedicated server: install the Half-Life Dedicated Server (Steam app 90) with SteamCMD, copy the mod archive into it so that the `rcreforged` folder sits next to `valve`, and start it.

Windows (`cmd`):

```
steamcmd.exe +force_install_dir C:\hlds +login anonymous +app_update 90 validate +quit
cd C:\hlds
hlds.exe -console -game rcreforged +maxplayers 8 +map crossfire
```

Linux:

```
./steamcmd.sh +@sSteamCmdForcePlatformType linux +force_install_dir ~/hlds +login anonymous +app_update 90 validate +quit
cd ~/hlds
./hlds_run -game rcreforged +maxplayers 8 +map crossfire
```

If SteamCMD stops with an error, run the first command again. Open UDP port 27015 on the firewall and the router so other players can connect. Bot administrators are listed in `rcreforged/rcbot/bot_users.ini` (name, password, access level, Steam ID).

## Building from source

Everything at once (Linux and Windows libraries and the release archive): run `./build-all.sh` (needs Docker; on Windows use WSL 2). The first run downloads the Microsoft build tools and asks you to accept their license: `ACCEPT_MSVC_LICENSE=1 ./build-all.sh`. The result is in `rcreforged` and `dist/`.

Or one system at a time:

Windows: run `build-win.bat`. It finds Visual Studio (or offers to install Build Tools through winget), builds the 32-bit `hl.dll`, `rcbot.dll` and `client.dll` and copies them into `rcreforged`.

Linux: run `./build.sh` (needs Docker; the build runs in Ubuntu 20.04, 32-bit). The resulting `hl.so`, `rcbot.so` and `client.so` are placed in `rcreforged`.

## Sources

| What | Source |
|---|---|
| Idea: rocket crowbar, gravity grenades | the Rocket Crowbar mod (Andlin, 2006): [ModDB](https://www.moddb.com/mods/rocket-crowbar-hl2), [Valve Developer Community](https://developer.valvesoftware.com/wiki/Rocket_Crowbar:_Source) |
| Game code (dlls, cl_dll, pm_shared) | Half-Life SDK, Valve: https://github.com/ValveSoftware/halflife (SDK license, file `LICENSE`) |
| Code rework | https://github.com/urgorri/halflife-refactored (Gastón Urgorri) |
| Bots | RCBot by Cheeseh: https://github.com/APGRoboCop/rcbotold (GPL v3, `external/rcbot/LICENSE`), built here as a separate library, `rcbot.dll` / `rcbot.so` |
| SDL2 | https://libsdl.org |

## License

Game code: Half Life 1 SDK License, Valve (`LICENSE`). Bots: GPL v3 (`external/rcbot/LICENSE`, source at https://github.com/TAPOKSYS/rocket-crowbar-reforged/tree/main/external/rcbot). The rest follows the original SDK license: non-commercial use only.

Both license texts are included in the release archive under `rcreforged/licenses/`, and the standalone installers (`install-win.bat`, `install-linux.sh`) are attached to each release and placed next to the `rcreforged` folder in the archive. To check that the README, installers and `rcr/version/` use the same version, run `./sync-version.sh --check`.
