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

gtk64: gtk64.c
	$(CC) $(CFLAGS) $(TARGET_ARCH) $(CPPFLAGS) -o $@ $< $(LDFLAGS) $(LDLIBS)

install: gtk64
	$(INSTALL) -d $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/share/applications
	$(INSTALL) -m 0755 $(INSTALL_STRIP_FLAG) gtk64 $(DESTDIR)$(PREFIX)/bin/gtk64
	sed 's|@BINDIR@|$(PREFIX)/bin|' gtk64.desktop.in > $(DESTDIR)$(PREFIX)/share/applications/gtk64.desktop

clean:
	rm -f gtk64

.PHONY: all install clean
