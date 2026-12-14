# PS4 Game Vault

PS4 Game Vault is a native SDL2 homebrew dashboard for GoldHEN-enabled PS4 systems.

## Version 01.02 / dashboard 0.3

This build turns the dashboard shell into a usable read-only inventory interface.

### Implemented
- D-pad and left-stick navigation.
- Cross opens the selected module; Circle returns to the main menu.
- Game Library scans visible app directories under `/user/app` and `/system/app`, listing directory names only.
- Installed Game Inventory scans visible app directories under `/user/app`, without copying or opening retail game content.
- Updates and DLC inventory scans visible folder names under `/user/patch` and `/user/addcont`.
- Storage Manager reports filesystem free and total space for app, user, system, and two common USB mount paths when accessible.
- Settings displays the package identity, display mode, and detected SDL joystick name.
- Options refreshes inventory or storage information.

### Intentionally unavailable
- Disc dumping/decryption and retail game backup.
- Retail FPKG creation, license handling, or repackaging.
- Installing packages from inside Game Vault; use the trusted GoldHEN package installer.
- Direct access to protected save data. Use the PS4 system save-data export features.
- Downloading or installing updates and DLC.

These limits avoid modifying protected retail content or bypassing licenses. Directory visibility varies by firmware, permissions, and mount state; an empty list does not prove no games are installed.

## Build
GitHub Actions uses OpenOrbis PS4 Toolchain v0.5.4 and OpenOrbis SDL2. A successful build verifies compilation and packaging only; each new package still needs testing on the target PS4.

## Package identity
- Display name: PS4 Game Vault
- Title ID: `GVLT00001`
- Package version: `01.02`
