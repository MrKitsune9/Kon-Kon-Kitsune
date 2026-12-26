# Kitsune Fly - Makefile para o OpenOrbis PS4 Toolchain (WSL2/Linux)
#
# Este Makefile já compilou e gerou o .pkg no WSL2 com o toolchain pacbrew
# (/opt/pacbrew/ps4/openorbis). Se o seu estiver em outro lugar, use
#   make OO_PS4_TOOLCHAIN=/outro/caminho
#
# Uso:
#   make sfo      # gera sce_sys/param.sfo (só precisa uma vez)
#   make          # compila e monta o .pkg

TITLE       := Kon-Kon Kitsune
VERSION     := 01.00
TITLE_ID    := KFLY00001
CONTENT_ID  := IV0000-KFLY00001_00-KITSUNEFLY000000

OO_PS4_TOOLCHAIN ?= /opt/pacbrew/ps4/openorbis
TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)

# o PkgTool (.NET) aborta sem a biblioteca ICU; este modo dispensa ela
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
PROJDIR     := $(shell basename $(CURDIR))
INTDIR      := build
SOURCES     := main_ps4.c kitsune_core.c ps4_video.c
OBJS        := $(addprefix $(INTDIR)/,$(SOURCES:.c=.o))

# Caminho do SDL2 já compilado para o PS4 (ajuste se o seu estiver em outro lugar)
SDL2_DIR    ?= $(TOOLCHAIN)/usr

# bibliotecas do SDL2 do pacbrew (conferidas em usr/lib/pkgconfig/sdl2.pc)
LIBS        := -lSceAudioOut -lSceUserService -lScePad -lSceVideoOut -lSceSystemService -lSceSysmodule -lc -lkernel -lm

ifeq ($(shell uname -s),Darwin)
  CDIR := macos
else ifeq ($(OS),Windows_NT)
  CDIR := windows
else
  CDIR := linux
endif

CC := clang
LD := ld.lld

CFLAGS  := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -c \
           -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include \
           -DKF_PS4=1
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr \
           -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o

AUTHINFO := "000000000000000000000000001C004000FF000000000080000000000000000000000000000000000000008000400040000000000000008000000000000000080040FFFF000000F000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"

PKGTOOL := $(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core
SFO     := sce_sys/param.sfo

all: $(CONTENT_ID).pkg

$(INTDIR)/%.o: %.c kitsune_core.h kitsune_core_2.inc kitsune_text.inc ps4_video.h body_sprites.h
	@mkdir -p $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<

$(INTDIR)/$(PROJDIR).elf: $(OBJS)
	$(LD) $(OBJS) -o $@ $(LDFLAGS)

$(INTDIR)/eboot.bin: $(INTDIR)/$(PROJDIR).elf
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$< --out=$(INTDIR)/$(PROJDIR).oelf --eboot=$@ --paid 0x3800000000000035 --authinfo $(AUTHINFO)

eboot.bin: $(INTDIR)/eboot.bin
	cp $< $@

# módulos do sistema que os samples do OpenOrbis levam dentro do PKG
PRX := $(wildcard sce_module/*.prx)

# copia libc.prx, libSceFios2.prx e right.sprx do sample piglet do toolchain
prx:
	@mkdir -p sce_module sce_sys/about
	@p=$$(find $(TOOLCHAIN)/samples/piglet -name right.sprx | head -n1); [ -n "$$p" ] && cp "$$p" sce_sys/about/ && echo "ok: right.sprx" || echo "NAO ACHEI: right.sprx"
	@for f in libc.prx libSceFios2.prx; do \
	  p=$$(find $(TOOLCHAIN)/.. $(TOOLCHAIN) -name $$f 2>/dev/null | head -n1); \
	  if [ -n "$$p" ]; then cp "$$p" sce_module/ && echo "ok: $$f <- $$p"; \
	  else echo "NAO ACHEI: $$f"; fi; \
	done

pkg.gp4: eboot.bin $(SFO) sce_sys/icon0.png sce_sys/about/right.sprx $(PRX)
	$(TOOLCHAIN)/bin/$(CDIR)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx $(PRX)"

$(CONTENT_ID).pkg: pkg.gp4
	$(PKGTOOL) pkg_build pkg.gp4 .

# gera o param.sfo (metadados do app). Alternativa: copiar o param.sfo de um
# sample do OpenOrbis e editar TITLE / TITLE_ID / CONTENT_ID.
sfo:
	@mkdir -p sce_sys
	@rm -f $(SFO)
	$(PKGTOOL) sfo_new $(SFO)
	$(PKGTOOL) sfo_setentry $(SFO) APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKGTOOL) sfo_setentry $(SFO) APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKGTOOL) sfo_setentry $(SFO) ATTRIBUTE --type Integer --maxsize 4 --value 0x2
	$(PKGTOOL) sfo_setentry $(SFO) CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKGTOOL) sfo_setentry $(SFO) CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKGTOOL) sfo_setentry $(SFO) DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $(SFO) SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $(SFO) TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKGTOOL) sfo_setentry $(SFO) TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKGTOOL) sfo_setentry $(SFO) VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

clean:
	rm -rf $(INTDIR) $(CONTENT_ID).pkg eboot.bin pkg.gp4

.PHONY: all sfo clean prx
