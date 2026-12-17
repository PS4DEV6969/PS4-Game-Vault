# PS4 Game Vault

PS4 Game Vault is a native SDL2 homebrew dashboard for GoldHEN-enabled PS4 systems.

## Hardware test status

**PS4 boot confirmed for version 01.01.** installed and launched that package on a physical PS4 and confirmed that the dashboard appeared and that the D-pad and left analog stick navigated correctly.

This confirms the 01.01 dashboard boot and basic navigation only. Later versions must be tested separately on the target PS4.

## Version 01.05 / dashboard 0.6

### Implemented
- D-pad and left-stick navigation; Cross opens a module and Circle returns to the main menu.
- Game Library and Installed Game Inventory show visible app directory names only.
- Updates and DLC inventory shows visible folder names only.
- Storage Manager no longer uses generic `statvfs("/")` output as if it were the PS4 console's available game-storage capacity.
- Storage Manager reports the bytes and file count inside Game Vault's own app-data directory only. This is an app-specific usage measurement, not total console storage or remaining free space.
- Options rescans Game Vault app-data usage.
- USB devices and protected system storage are explicitly identified as unavailable to this app sandbox.
- Settings shows package identity, display mode, and detected SDL joystick name.
- PKG Installer remains removed; install compatible homebrew packages manually through GoldHEN Package Installer.

Inventory screens read directory names only. Directory visibility varies by firmware, permissions, and mount state; an empty list does not prove no games are installed.

### Intentionally unavailable
- Console-wide free-space reporting through an unverified API.
- Disc dumping/decryption, retail game copying, retail FPKG creation, or license handling.
- Direct protected save-data access.
- Update/DLC downloading or installation.
- Installing packages from inside Game Vault.

These limits avoid misleading capacity figures and do not modify protected retail content or bypass licenses.

## Build and testing

GitHub Actions builds with OpenOrbis PS4 Toolchain v0.5.4 and OpenOrbis SDL2. A successful build verifies compilation and packaging only. Version 01.05 must still be installed and tested on the target PS4; the confirmed 01.01 hardware test does not establish later runtime compatibility.

## Package identity
- Display name: PS4 Game Vault
- Title ID: `GVLT00001`
- New revision package: `01.05`


## Version 01.06 USB Manager
- USB Manager probes /mnt/usb0 through /mnt/usb7 at runtime and lists only mount points that the application can open.
- Displays filesystem capacity and available space when statvfs succeeds.
- Cross opens a detected USB root or subfolder; directory entries and file names are shown read-only.
- Circle returns from a folder to the USB device list, then to the dashboard.
- Options refreshes the USB probe or current folder.
- USB detection is subject to the PS4 firmware, mount state, and the app's actual filesystem permissions. A successful build does not prove USB access on-console; the 01.06 package must be tested with a USB drive connected.
