SHELL := /bin/bash

TITLE       := PS4 Game Vault
VERSION     := 01.00
TITLE_ID    := GVLT00001
CONTENT_ID  := IV0000-GVLT00001_00-PS4GAMEVAULT0001

TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
PKGTOOLS    := $(TOOLCHAIN)/bin/linux
CC          := $(TOOLCHAIN)/bin/clang
CXX         := $(TOOLCHAIN)/bin/clang++
LD          := $(TOOLCHAIN)/bin/ld.lld

SRCDIR      := src
BUILDDIR    := build
CPPFILES    := $(wildcard $(SRCDIR)/*.cpp)
OBJS        := $(patsubst $(SRCDIR)/%.cpp,$(BUILDDIR)/%.o,$(CPPFILES))
LIBMODULES  := $(wildcard sce_module/*)

LIBS        := -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lSDL2
# Use the actual OpenOrbis compiler and FreeBSD/PS4 sysroot, including POSIX declarations.
CFLAGS      := --target=x86_64-pc-freebsd12-elf -D__PS4__ -D__OPENORBIS__ -D__ORBIS__ -D_POSIX_C_SOURCE=200809L -fPIC -funwind-tables -c -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -I$(TOOLCHAIN)/usr/include -isystem $(TOOLCHAIN)/include/SDL2
CXXFLAGS    := $(CFLAGS) -std=c++17 -isystem $(TOOLCHAIN)/include/c++/v1
LDFLAGS     := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib -L$(TOOLCHAIN)/usr/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o

.PHONY: all help check source-archive clean
.DEFAULT_GOAL := all

help:
	@echo "Targets:"
	@echo "  all             Build the PS4 eboot.bin and installable PKG"
	@echo "  check           Verify the organized source tree"
	@echo "  source-archive  Create a source-only ZIP"
	@echo "  clean           Remove generated build and package files"

check:
	@test -f src/main.cpp || (echo "Missing src/main.cpp" && exit 1)
	@test -f sce_sys/icon0.png || (echo "Missing sce_sys/icon0.png" && exit 1)
	@test -f README.md || (echo "Missing README.md" && exit 1)
	@test -f BUILD_STATUS.txt || (echo "Missing BUILD_STATUS.txt" && exit 1)
	@test -f .github/workflows/build.yml || (echo "Missing GitHub Actions workflow" && exit 1)
	@test -n "$(OO_PS4_TOOLCHAIN)" || (echo "OO_PS4_TOOLCHAIN is not set" && exit 1)
	@test -x "$(CXX)" || (echo "OpenOrbis clang++ not found: $(CXX)" && exit 1)
	@echo "Source layout and OpenOrbis compiler checks passed."

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

eboot.bin: $(OBJS)
	$(LD) $(OBJS) -o $(BUILDDIR)/gamevault.elf $(LDFLAGS)
	$(PKGTOOLS)/create-fself -in=$(BUILDDIR)/gamevault.elf -out=$(BUILDDIR)/gamevault.oelf --eboot "eboot.bin" --paid 0x3800000000000011
	cp $(BUILDDIR)/gamevault.oelf eboot.bin

sce_sys/param.sfo: Makefile
	$(PKGTOOLS)/PkgTool.Core sfo_new $@
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKGTOOLS)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png $(LIBMODULES)
	$(PKGTOOLS)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"

$(CONTENT_ID).pkg: pkg.gp4
	$(PKGTOOLS)/PkgTool.Core pkg_build $< .

all: check $(CONTENT_ID).pkg

source-archive: check
	mkdir -p dist
	rm -f dist/PS4-Game-Vault-source.zip
	zip -qr dist/PS4-Game-Vault-source.zip README.md BUILD_STATUS.txt Makefile src sce_sys docs .github
	@echo "Created dist/PS4-Game-Vault-source.zip (source only; not a PS4 PKG)."

clean:
	rm -rf $(BUILDDIR) eboot.bin pkg.gp4 sce_sys/param.sfo *.pkg dist
