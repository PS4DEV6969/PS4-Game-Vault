# PS4 Game Vault

PS4 Game Vault is a native SDL2 homebrew dashboard for GoldHEN-enabled PS4 systems.

## Hardware test status

<badge>PS4 boot confirmed</badge>

**Version 01.01 has been successfully installed and launched on a physical PS4.** The user confirmed that the dashboard appears on the console and that navigation works with both the D-pad and left analog stick.

This is a real-console boot test, not a claim that every menu feature or every PS4 firmware configuration has been tested. In the tested 01.01 build, menu entries are still mostly a dashboard prototype; Cross-button actions for the modules are not yet enabled.

The successful GitHub Actions build produced a package containing:
- `IV0000-GVLT00001_00-PS4GAMEVAULT0001.pkg`
- `eboot.bin`
- `build/gamevault.elf`
- `build/gamevault.oelf`

## Package identity

- Display name: PS4 Game Vault
- Title ID: `GVLT00001`
- Hardware-tested version: `01.01`
- Target environment tested: GoldHEN-enabled PS4

## Current application features

- SDL2 fullscreen dashboard.
- D-pad navigation.
- Left analog stick navigation.
- PS4 package builds through the repository's GitHub Actions workflow.
- Software-surface rendering path for compatibility with the OpenOrbis SDL2 PS4 port.

The Game Library, installed-game inventory, storage tools, and other interactive modules are being developed separately; do not assume they are present in the hardware-tested 01.01 package.

## Safety and scope

Use only content you are authorized to manage. This project does not implement retail disc decryption, retail-game license handling, or retail-game repackaging. Protected retail content and privileged system operations are outside the current implementation. Keep ordinary console backups before testing homebrew.
