# PS4 Game Vault

PS4 Game Vault is a native homebrew project for GoldHEN-enabled PS4 systems. The current codebase is an **SDL2 dashboard prototype**, not a finished game-backup utility.

## Current state

- The v0.1 dashboard source is organized under `src/`.
- The PS4 application icon is stored at `sce_sys/icon0.png`.
- The menu currently displays planned tools; backup, package-building, package-installation, update/DLC, and save-data functions are **not implemented**.
- No retail game licenses are copied, altered, or generated.
- The repository's GitHub Actions workflow checks the source layout and creates a source archive. It does **not** compile a PS4 executable or produce an installable PKG.

## Repository layout

```text
.
├── .github/
│   └── workflows/
│       └── build.yml
├── archive/
│   └── source-archives/
│       └── PS4_Game_Vault_v0.1_source.zip
├── docs/
│   └── PROJECT_STRUCTURE.md
├── sce_sys/
│   └── icon0.png
├── src/
│   └── main.cpp
├── BUILD_STATUS.txt
├── Makefile
└── README.md
```

## Build and checks

Run the repository checks and create a source-only archive:

```sh
make check
make source-archive
```

The archive is written to `dist/PS4-Game-Vault-source.zip`.

A real PS4 build still requires a compatible OpenOrbis PS4 toolchain and an SDL2 library built for that target. Those target-specific build steps are not claimed to work until they are configured and verified with an actual successful build log.

## Controls in the current prototype

- D-pad up/down: move through the menu
- Cross / A: select the highlighted item (currently displays its status)
- Circle / B: return to the main-menu status
- Options / Start: refresh the storage summary

## Safety and scope

Use only content you are authorized to back up. The current prototype does not access protected game or disc data. Do not install packages from unverified builds; keep ordinary console backups before testing homebrew.

See [docs/PROJECT_STRUCTURE.md](docs/PROJECT_STRUCTURE.md) for the project organization and development boundaries.
