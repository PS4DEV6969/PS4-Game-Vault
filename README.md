# PS4 Game Vault

PS4 Game Vault is a native SDL2 homebrew dashboard for GoldHEN-enabled PS4 systems.

## Hardware test status

**PS4 boot confirmed for version 01.01.** The user installed and launched that package on a physical PS4 and confirmed that the dashboard appeared and that the D-pad and left analog stick navigated correctly.

This confirms the 01.01 dashboard boot and basic navigation only. It does not mean every menu module or later version has been tested on hardware.

## Version 01.04 / dashboard 0.5

This revision adds read-only inventory and storage screens.

### Implemented in this revision
- D-pad and left-stick navigation.
- Cross opens the selected module; Circle returns to the main menu.
- Game Library lists visible app directory names under `/user/app` and `/system/app`.
- Installed Game Inventory lists visible app directory names under `/user/app`.
- Updates and DLC inventory lists visible folder names under `/user/patch` and `/user/addcont`.
- Storage Manager reports filesystem capacity visible inside the app sandbox and the Game Vault app-data filesystem.
- USB and protected system storage are labeled as restricted when they are not exposed to the app sandbox; the dashboard does not misreport those paths as unmounted.
- Storage values refresh automatically while the screen is open.
- Settings displays package identity, display mode, and detected SDL joystick name.
- Options refreshes inventory screens; storage values are recalculated continuously.
- PKG Installer is intentionally omitted from the dashboard; install packages manually through GoldHEN Package Installer.

Inventory screens read directory names only. Directory visibility varies by firmware, permissions, and mount state; an empty list does not prove no games are installed.

### Intentionally unavailable
- Disc dumping/decryption and retail game backup.
- Retail FPKG creation, license handling, or repackaging.
- Installing packages from inside Game Vault; use GoldHEN Package Installer manually.
- Direct access to protected save data; use PS4 system save-data export features.
- Downloading or installing updates and DLC.

These limits avoid modifying protected retail content or bypassing licenses.

## Build and testing

GitHub Actions uses OpenOrbis PS4 Toolchain v0.5.4 and OpenOrbis SDL2. A successful build verifies compilation and packaging only. Version 01.04 must still be installed and tested on the target PS4; the confirmed 01.01 hardware test does not establish later runtime compatibility.

## Package identity
- Display name: PS4 Game Vault
- Title ID: `GVLT00001`
- Hardware-tested package: `01.01`
- New revision package: `01.04`
