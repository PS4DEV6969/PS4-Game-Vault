# PS4 Game Vault

PS4 Game Vault is a native SDL2 homebrew dashboard prototype for GoldHEN-enabled PS4 systems.

## Current build

GitHub Actions is configured to download the OpenOrbis PS4 Toolchain v0.5.4, compile `src/main.cpp` for the PS4, convert the executable to `eboot.bin`, and package it as a homebrew `.pkg`. The workflow uploads the package and executable as a build artifact.

A configured workflow is not proof of a successful build. Check the latest **Build PS4 Game Vault** run and its logs before treating any artifact as usable.

## Package identity

- Display name: PS4 Game Vault
- Title ID: `GVLT00001`
- Version: `01.00`

## Current application features

- SDL2 fullscreen dashboard shell.
- D-pad navigation and Cross/Circle controller actions.
- Basic app-data free-space display where the SDL2 PS4 port supports the required path.

The menu entries for disc backup, installed-game backup, FPKG creation, package installation, updates/DLC, and save backup remain placeholders. They do not access or modify protected game/disc data. No retail game licenses are copied, altered, or generated.

## Build output

A successful Actions run should upload an artifact named `PS4-Game-Vault-PS4-build` containing the `.pkg`, `eboot.bin`, and intermediate ELF files.

Do not install a package unless the build job completed successfully. Even after a successful compile and package step, the application still needs to be tested on the target PS4; no console runtime test is claimed.

## Safety and scope

Use only content you are authorized to back up. This project does not implement retail disc decryption, license handling, or retail-game repackaging. Keep ordinary console backups before testing homebrew.
