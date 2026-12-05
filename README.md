# PS4 Game Vault v0.1 (source project)

A native PS4 homebrew **interface shell** for GoldHEN users. This first milestone provides a controller-navigable SDL2 dashboard and an app-data free-space query where the SDL2 port exposes a writable preference directory.

## Important: what this build is and is not

- This is source code, **not a precompiled `.pkg`**.
- It has not been compiled or tested on a PS4. A compatible OpenOrbis toolchain and SDL2 library for that toolchain are required.
- The menu entries for disc dumping, installed-game backup, FPKG creation, PKG installation, updates/DLC, and save backup are currently placeholders. They do not access or modify game data.
- No retail licenses are copied, altered, or generated. Use only backups and content you are authorized to preserve.
- Do not install a package produced from an unverified build. Test homebrew at your own risk and keep ordinary PS4 backups.

## Build environment

Use the OpenOrbis PS4 Toolchain and its SDL2 sample/library setup. The OpenOrbis toolchain is available at:

https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain

Set `OO_PS4_TOOLCHAIN` to the extracted toolchain directory. Ensure the SDL2 headers and `libSDL2` for the OpenOrbis target are present in that toolchain. Then run:

```sh
make
```

The Makefile follows the OpenOrbis sample packaging flow and is a starting point; toolchain versions can differ, so the first build may require adjustments. Output package name is based on the content ID in the Makefile.

## Controls

- D-pad up/down: move through the menu
- Cross / A: select the highlighted item (currently shows its status)
- Circle / B: return to the main-menu status
- Options / Start: refresh the storage summary

## v0.1 test checklist

1. Confirm the app launches and displays the dashboard.
2. Confirm D-pad navigation and Cross/Circle controls work.
3. Open Storage Manager and confirm whether the app-data path can be queried.
4. Report any crash, blank screen, build error, or controller issue with a photo or exact error text.

## Next development milestone

After the shell is confirmed working on the target console, implement a safe library/catalogue and verified storage handling. Disc/game dumping and FPKG packaging require separate, firmware-tested integration; they are deliberately not represented as working features in this prototype.
