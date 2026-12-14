# PS4 Game Vault

PS4 Game Vault is a native SDL2 homebrew dashboard prototype for GoldHEN-enabled PS4 systems.

## Current build

The first PS4 package compiled successfully but crashed when tested on hardware. The runtime-fix branch switches to the software-surface rendering path used by the OpenOrbis SDL2 sample and builds/stages the required `libc.prx` and `libSceFios2.prx` modules. A new physical-console test is still required.

The successful workflow run uploaded the artifact `PS4-Game-Vault-PS4-build`, containing:
- `IV0000-GVLT00001_00-PS4GAMEVAULT0001.pkg`
- `eboot.bin`
- `build/gamevault.elf`
- `build/gamevault.oelf`

The package and ELF were verified in the uploaded artifact. The application has **not yet been tested on the target PS4**, so console compatibility and runtime behavior are not claimed.

## Package identity

- Display name: PS4 Game Vault
- Title ID: `GVLT00001`
- Version: `01.01` (runtime-fix candidate)

## Current application features

- SDL2 fullscreen dashboard shell.
- D-pad navigation and Cross/Circle controller actions.
- Basic app-data free-space display where the SDL2 PS4 port supports the required path.

The menu entries for disc backup, installed-game backup, FPKG creation, package installation, updates/DLC, and save backup remain placeholders. They do not access or modify protected game/disc data. No retail game licenses are copied, altered, or generated.

## Safety and scope

Use only content you are authorized to back up. This project does not implement retail disc decryption, license handling, or retail-game repackaging. Keep ordinary console backups before testing homebrew.
