SHELL := /bin/sh

.PHONY: help check source-archive clean

help:
	@echo "Targets:"
	@echo "  check           Verify the organized source tree"
	@echo "  source-archive  Create a ZIP containing the source project"
	@echo "  clean           Remove generated source archives"

check:
	@test -f src/main.cpp || (echo "Missing src/main.cpp" && exit 1)
	@test -f sce_sys/icon0.png || (echo "Missing sce_sys/icon0.png" && exit 1)
	@test -f README.md || (echo "Missing README.md" && exit 1)
	@test -f BUILD_STATUS.txt || (echo "Missing BUILD_STATUS.txt" && exit 1)
	@test -f .github/workflows/build.yml || (echo "Missing GitHub Actions workflow" && exit 1)
	@echo "Source layout check passed."

source-archive: check
	@mkdir -p dist
	@rm -f dist/PS4-Game-Vault-source.zip
	@zip -qr dist/PS4-Game-Vault-source.zip README.md BUILD_STATUS.txt Makefile src sce_sys docs .github
	@echo "Created dist/PS4-Game-Vault-source.zip (source only; not a PS4 PKG)."

clean:
	@rm -rf dist
