# GTK64 - Mupen64Plus-GTK2 launcher
#   make [CROSS_COMPILE=powerpc-linux-gnu-] [TARGET_ARCH="-mcpu=powerpc ..."]
#   make install [PREFIX=/usr/local] [DESTDIR=...]
CROSS_COMPILE ?=
CC         = $(CROSS_COMPILE)gcc
PKG_CONFIG ?= pkg-config
PREFIX     ?= /usr/local
OPTFLAGS   ?= -O2
CFLAGS     += $(OPTFLAGS) -Wall -Wno-deprecated-declarations -fsigned-char $(shell $(PKG_CONFIG) --cflags gtk+-2.0)
LDLIBS     += $(shell $(PKG_CONFIG) --libs gtk+-2.0)
INSTALL    ?= install

all: gtk64

gtk64: gtk64.c gtk64_logo.h
	$(CC) $(CFLAGS) $(TARGET_ARCH) $(CPPFLAGS) -o $@ $< $(LDFLAGS) $(LDLIBS)

install: gtk64
	$(INSTALL) -d $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/share/applications
	$(INSTALL) -m 0755 $(INSTALL_STRIP_FLAG) gtk64 $(DESTDIR)$(PREFIX)/bin/gtk64
	sed -e 's|@BINDIR@|$(PREFIX)/bin|' -e 's|@ICONDIR@|$(PREFIX)/share/pixmaps|' gtk64.desktop.in > $(DESTDIR)$(PREFIX)/share/applications/gtk64.desktop
	$(INSTALL) -d $(DESTDIR)$(PREFIX)/share/pixmaps
	$(INSTALL) -m 0644 gtk64.png $(DESTDIR)$(PREFIX)/share/pixmaps/gtk64.png

# Regenerate the embedded logo after changing gtk64.png (needs python3).
logo:
	python3 -c 'import sys; d=open("gtk64.png","rb").read(); print("/* Generated from gtk64.png (make logo). Do not edit. */\nstatic const unsigned char gtk64_logo_png[] = {"); [print("    "+", ".join("0x%02x"%b for b in d[i:i+12])+",") for i in range(0,len(d),12)]; print("};\nstatic const unsigned int gtk64_logo_png_len = %d;"%len(d))' > gtk64_logo.h

clean:
	rm -f gtk64

.PHONY: all install clean logo
