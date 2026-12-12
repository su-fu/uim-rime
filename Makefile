CC ?= gcc
CFLAGS ?= -O2 -g -Wall
PKG_CONFIG ?= pkg-config

PLUGINDIR ?= $(shell $(PKG_CONFIG) --variable=libdir uim)/uim/plugin
SCMDIR ?= $(shell $(PKG_CONFIG) --variable=uim_scmdir uim)
RIME_DATA_DIR ?= $(shell $(PKG_CONFIG) --variable=pkgdatadir rime)

PKG_CFLAGS = $(shell $(PKG_CONFIG) --cflags uim rime)
PKG_LIBS = $(shell $(PKG_CONFIG) --libs uim rime)

all: libuim-rime.so

libuim-rime.so: rime.c
	$(CC) $(CFLAGS) -fPIC -shared -DRIME_DATA_DIR='"$(RIME_DATA_DIR)"' \
		$(PKG_CFLAGS) -o $@ $< $(PKG_LIBS) $(LDFLAGS)

install: libuim-rime.so
	install -D -m 644 libuim-rime.so $(DESTDIR)$(PLUGINDIR)/libuim-rime.so
	install -D -m 644 rime.scm $(DESTDIR)$(SCMDIR)/rime.scm
	if [ -z "$(DESTDIR)" ]; then uim-module-manager --register rime; fi

uninstall:
	-uim-module-manager --unregister rime
	rm -f $(DESTDIR)$(PLUGINDIR)/libuim-rime.so $(DESTDIR)$(SCMDIR)/rime.scm

test: libuim-rime.so
	python3 test/ptytest.py nihao ' '

clean:
	rm -f libuim-rime.so

.PHONY: all install uninstall test clean
