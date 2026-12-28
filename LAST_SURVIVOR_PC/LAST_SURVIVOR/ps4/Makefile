# Basado en el Makefile del ejemplo SDL2 de OpenOrbis. Ejecutar dentro de ps4/ (Linux)
TC := $(OO_PS4_TOOLCHAIN)
BIN := $(TC)/bin/linux
CONTENT_ID := IV0000-BREW00777_00-LASTSURVIVOR0000
LIBS := -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSDL2
CXXFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -std=gnu++17 -O3 -ffast-math -march=btver2 -DPS4 -isysroot $(TC) -isystem $(TC)/include -isystem $(TC)/include/c++/v1
MODS := sce_module/libc.prx sce_module/libSceFios2.prx
SFO = $(BIN)/PkgTool.Core sfo_setentry sce_sys/param.sfo
all: $(CONTENT_ID).pkg
main.o: ../src/main.cpp ../src/game.h ../src/gfx.h ../src/meta.h ../src/audio.h
	clang++ $(CXXFLAGS) -c $< -o $@
eboot.bin: main.o
	ld.lld -m elf_x86_64 -pie --script $(TC)/link.x --eh-frame-hdr -L$(TC)/lib $(LIBS) $(TC)/lib/crt1.o main.o -o game.elf
	$(BIN)/create-fself -in=game.elf -out=game.oelf --eboot eboot.bin --paid 0x3800000000000011
# modulos y right.sprx se copian del toolchain, no se redistribuyen en este ZIP
$(MODS) sce_sys/about/right.sprx:
	mkdir -p $(@D) && cp "$$(find $(TC)/samples -name $(@F) | head -1)" $@
sce_sys/param.sfo: Makefile
	$(BIN)/PkgTool.Core sfo_new $@
	$(SFO) APP_TYPE --type Integer --maxsize 4 --value 1
	$(SFO) APP_VER --type Utf8 --maxsize 8 --value 1.00
	$(SFO) ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(SFO) CATEGORY --type Utf8 --maxsize 4 --value gd
	$(SFO) CONTENT_ID --type Utf8 --maxsize 48 --value $(CONTENT_ID)
	$(SFO) DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 16
	$(SFO) SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(SFO) TITLE --type Utf8 --maxsize 128 --value 'LAST SURVIVOR'
	$(SFO) TITLE_ID --type Utf8 --maxsize 12 --value BREW00777
	$(SFO) VERSION --type Utf8 --maxsize 8 --value 1.00
pkg.gp4: eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png $(MODS)
	$(BIN)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"
$(CONTENT_ID).pkg: pkg.gp4
	$(BIN)/PkgTool.Core pkg_build $< .
