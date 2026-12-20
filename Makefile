TITLE       := EasyPSInstall
VERSION     := 0.1.0
TITLE_ID    := EASY00001
CONTENT_ID  := IV0000-EASY00001_00-EASYPSINSTALL000

TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
INTDIR      := build/obj
MODULE_DIR  := sce_module
MODULES     := $(MODULE_DIR)/libc.prx $(MODULE_DIR)/libSceFios2.prx

LIBS        := -lc -lkernel -lc++ -lSceUserService -lSceVideoOut \
               -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lSDL2

CPPFILES    := $(shell find src -type f -name '*.cpp')
OBJS        := $(patsubst src/%.cpp,$(INTDIR)/%.o,$(CPPFILES))

CXX         = clang++-18
LD          = ld.lld-18
CDIR        := linux

CXXFLAGS    := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables \
               -std=c++17 -D_POSIX_C_SOURCE=200809L -O2 -Wall -Wextra -Wpedantic -c \
               -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include \
               -isystem $(TOOLCHAIN)/include/c++/v1 -isystem $(SDL_INCLUDE_DIR) -Isrc

LDFLAGS     := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x \
               --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) \
               $(TOOLCHAIN)/lib/crt1.o

PKGTOOL     := $(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core
CREATE_FSELF:= $(TOOLCHAIN)/bin/$(CDIR)/create-fself
CREATE_GP4  := $(TOOLCHAIN)/bin/$(CDIR)/create-gp4
PKG         := $(CONTENT_ID).pkg

.PHONY: all clean check-toolchain

all: $(PKG)

check-toolchain:
	@test -n "$(OO_PS4_TOOLCHAIN)" || (echo "OO_PS4_TOOLCHAIN is not set"; exit 1)
	@test -x "$(PKGTOOL)" || (echo "Missing $(PKGTOOL)"; exit 1)
	@test -x "$(CREATE_FSELF)" || (echo "Missing $(CREATE_FSELF)"; exit 1)
	@test -x "$(CREATE_GP4)" || (echo "Missing $(CREATE_GP4)"; exit 1)
	@test -s "$(TOOLCHAIN)/bin/data/modules/libc.prx" || (echo "Missing OpenOrbis runtime module: libc.prx"; exit 1)
	@test -s "$(TOOLCHAIN)/bin/data/modules/libSceFios2.prx" || (echo "Missing OpenOrbis runtime module: libSceFios2.prx"; exit 1)

$(INTDIR):
	mkdir -p $@

$(INTDIR)/%.o: src/%.cpp | $(INTDIR)
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $<

build/EasyPSInstall.elf: $(OBJS) | build
	$(LD) $(OBJS) -o $@ $(LDFLAGS)

build:
	mkdir -p build

eboot.bin: build/EasyPSInstall.elf check-toolchain
	$(CREATE_FSELF) -in=$< -out=build/EasyPSInstall.oelf --eboot "$@" --paid 0x3800000000000011

$(MODULE_DIR)/%.prx: $(TOOLCHAIN)/bin/data/modules/%.prx
	mkdir -p $(MODULE_DIR)
	cp "$<" "$@"

sce_sys/param.sfo: Makefile check-toolchain
	mkdir -p sce_sys
	$(PKGTOOL) sfo_new $@
	$(PKGTOOL) sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKGTOOL) sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKGTOOL) sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKGTOOL) sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKGTOOL) sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKGTOOL) sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKGTOOL) sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

sce_sys/icon0.png: scripts/make_icon.py
	mkdir -p sce_sys
	python3 scripts/make_icon.py $@

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png $(MODULES)
	$(CREATE_GP4) -out $@ --content-id=$(CONTENT_ID) --files "$^"

$(PKG): pkg.gp4 check-toolchain
	$(PKGTOOL) pkg_build $< .

clean:
	rm -rf build eboot.bin pkg.gp4 $(PKG) sce_sys/param.sfo sce_sys/icon0.png
