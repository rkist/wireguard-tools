# SPDX-License-Identifier: GPL-2.0
#
# Copyright (C) 2015-2026 Jason A. Donenfeld <Jason@zx2c4.com>. All Rights Reserved.

PROG ?= cloudaccess
PKG_CONFIG ?= pkg-config
PREFIX ?= /usr
DESTDIR ?=
SYSCONFDIR ?= /etc
BINDIR ?= $(PREFIX)/bin
LIBDIR ?= $(PREFIX)/lib
MANDIR ?= $(PREFIX)/share/man
BASHCOMPDIR ?= $(PREFIX)/share/bash-completion/completions
SYSTEMDUNITDIR ?= $(shell $(PKG_CONFIG) --variable=systemdsystemunitdir systemd 2>/dev/null || echo "$(PREFIX)/lib/systemd/system")
RUNSTATEDIR ?= /var/run
WITH_BASHCOMPLETION ?=
WITH_WGQUICK ?=
WITH_SYSTEMDUNITS ?=

ifeq ($(WITH_BASHCOMPLETION),)
ifneq ($(strip $(wildcard $(BASHCOMPDIR))),)
WITH_BASHCOMPLETION := yes
endif
endif
ifeq ($(WITH_WGQUICK),)
ifneq ($(strip $(wildcard $(BINDIR)/bash)),)
WITH_WGQUICK := yes
endif
ifneq ($(strip $(wildcard $(DESTDIR)/bin/bash)),)
WITH_WGQUICK := yes
endif
endif
ifeq ($(WITH_SYSTEMDUNITS),)
ifneq ($(strip $(wildcard $(SYSTEMDUNITDIR))),)
WITH_SYSTEMDUNITS := yes
endif
endif

PLATFORM ?= $(shell uname -s | tr '[:upper:]' '[:lower:]')

CFLAGS ?= -O3
ifneq ($(wildcard uapi/$(PLATFORM)/.),)
CFLAGS += -isystem uapi/$(PLATFORM)
endif
CFLAGS += -std=gnu99 -D_GNU_SOURCE
CFLAGS += -Wall -Wextra
CFLAGS += -MMD -MP
CFLAGS += -DRUNSTATEDIR="\"$(RUNSTATEDIR)\""
CFLAGS += -DWG_QUICK_PATH="\"$(BINDIR)/wg-quick\""
ifeq ($(DEBUG),yes)
CFLAGS += -g
endif
WIREGUARD_TOOLS_VERSION = $(patsubst v%,%,$(shell GIT_DIR="$(PWD)/../.git" git describe --dirty 2>/dev/null))
ifneq ($(WIREGUARD_TOOLS_VERSION),)
CFLAGS += -D'WIREGUARD_TOOLS_VERSION="$(WIREGUARD_TOOLS_VERSION)"'
endif
ifeq ($(PLATFORM),freebsd)
LDLIBS += -lnv
endif
ifeq ($(PLATFORM),haiku)
LDLIBS += -lnetwork -lbsd
endif
ifeq ($(PLATFORM),windows)
CC := x86_64-w64-mingw32-clang
WINDRES := $(shell $(CC) $(CFLAGS) -print-prog-name=windres 2>/dev/null)
CFLAGS += -Iwincompat/include -include wincompat/compat.h -DWINVER=0x0A00 -D_WIN32_WINNT=0x0A00 -flto
LDLIBS += -lws2_32 -lsetupapi -lole32 -ladvapi32 -lntdll -Lwincompat
LDFLAGS += -flto -Wl,--dynamicbase -Wl,--nxcompat -Wl,--tsaware -mconsole
LDFLAGS += -Wl,--major-os-version=10 -Wl,--minor-os-version=0 -Wl,--major-subsystem-version=10 -Wl,--minor-subsystem-version=0
# The use of -Wl,/delayload: here implies we're using llvm-mingw
LDFLAGS += -Wl,/delayload:ws2_32.dll -Wl,/delayload:setupapi.dll -Wl,/delayload:ole32.dll -Wl,/delayload:advapi32.dll
VERSION := $(patsubst "%",%,$(filter "%",$(file < version.h)))
$(PROG): wincompat/libc.o wincompat/init.o wincompat/load_config.o wincompat/loader.o wincompat/resources.o
wincompat/resources.o: wincompat/resources.rc wincompat/manifest.xml
	$(WINDRES) -DVERSION_STR=$(VERSION) -O coff -c 65001 -i $< -o $@
endif

ifneq ($(V),1)
BUILT_IN_LINK.o := $(LINK.o)
LINK.o = @echo "  LD      $@";
LINK.o += $(BUILT_IN_LINK.o)
BUILT_IN_COMPILE.c := $(COMPILE.c)
COMPILE.c = @echo "  CC      $@";
COMPILE.c += $(BUILT_IN_COMPILE.c)
BUILT_IN_RM := $(RM)
RM := @a() { echo "  CLEAN   $$@"; $(BUILT_IN_RM) "$$@"; }; a
WINDRES := @a() { echo "  WINDRES $${@: -1}"; $(WINDRES) "$$@"; }; a
endif

$(PROG): $(sort $(patsubst %.c,%.o,$(wildcard *.c)))
	$(LINK.o) $^ $(LOADLIBES) $(LDLIBS) -o $@

# quick.o embeds WG_QUICK_PATH, which comes from BINDIR, so rebuild it whenever
# BINDIR changes, e.g. "make && sudo make install PREFIX=/usr/local".
quick.o: .wg-quick-path
.wg-quick-path: FORCE
	@[ "$$(cat $@ 2>/dev/null)" = '$(BINDIR)/wg-quick' ] || echo '$(BINDIR)/wg-quick' > $@

clean:
	$(RM) $(PROG) .wg-quick-path *.o *.d $(wildcard wincompat/*.o wincompat/*.lib wincompat/*.dll)

# The man pages, completions, wg-quick and systemd units call the tool as "wg", so
# installed copies are rewritten to call $(PROG). The script patterns only match
# command invocations, since the BSD wg-quick scripts also use "wg" as an
# interface type (e.g. "ifconfig wg create").
PROG_UPPER := $(shell echo '$(PROG)' | tr '[:lower:]' '[:upper:]')
SED_MAN := sed -E -e 's/^\.TH WG /.TH $(PROG_UPPER) /' -e 's/\\f([BIR])wg([[:space:]]|\\)/\\f\1$(PROG)\2/g' -e 's/(^|[[:space:](])wg([[:space:]]|$$)/\1$(PROG)\2/g'
SED_SCRIPT := sed -E -e 's/cmd wg /cmd $(PROG) /g' -e 's/([(]|^[[:space:]]*)wg show/\1$(PROG) show/g' -e 's/-F _wg_completion wg$$/-F _wg_completion $(PROG)/' -e 's|/wg syncconf|/$(PROG) syncconf|g' -e 's/wg\(8\)/$(PROG)(8)/g'
# The systemd units hard-code /usr/bin; point them at where the tools are installed.
SED_UNIT := $(SED_SCRIPT) -e 's|/usr/bin/|$(BINDIR)/|g'
# $(call install_rewritten,sed command,mode,source,destination)
install_rewritten = $(1) "$(3)" > "$(4)" && chmod $(2) "$(4)" && echo "$(3) -> $(4)"

install: $(PROG)
	@install -v -d "$(DESTDIR)$(BINDIR)" && install -v -m 0755 $(PROG) "$(DESTDIR)$(BINDIR)/$(PROG)"
	@install -v -d "$(DESTDIR)$(MANDIR)/man8" && $(call install_rewritten,$(SED_MAN),0644,man/wg.8,$(DESTDIR)$(MANDIR)/man8/$(PROG).8)
	@[ "$(WITH_BASHCOMPLETION)" = "yes" ] || exit 0; \
	install -v -d "$(DESTDIR)$(BASHCOMPDIR)" && $(call install_rewritten,$(SED_SCRIPT),0644,completion/wg.bash-completion,$(DESTDIR)$(BASHCOMPDIR)/$(PROG))
	@[ "$(WITH_WGQUICK)" = "yes" ] || exit 0; \
	$(call install_rewritten,$(SED_SCRIPT),0755,wg-quick/$(PLATFORM).bash,$(DESTDIR)$(BINDIR)/wg-quick) && install -v -m 0700 -d "$(DESTDIR)$(SYSCONFDIR)/wireguard"
	@[ "$(WITH_WGQUICK)" = "yes" ] || exit 0; \
	$(call install_rewritten,$(SED_MAN),0644,man/wg-quick.8,$(DESTDIR)$(MANDIR)/man8/wg-quick.8)
	@[ "$(WITH_WGQUICK)" = "yes" -a "$(WITH_BASHCOMPLETION)" = "yes" ] || exit 0; \
	$(call install_rewritten,$(SED_SCRIPT),0644,completion/wg-quick.bash-completion,$(DESTDIR)$(BASHCOMPDIR)/wg-quick)
	@[ "$(WITH_WGQUICK)" = "yes" -a "$(WITH_SYSTEMDUNITS)" = "yes" ] || exit 0; \
	install -v -d "$(DESTDIR)$(SYSTEMDUNITDIR)" && \
	for unit in systemd/*; do $(SED_UNIT) "$$unit" > "$(DESTDIR)$(SYSTEMDUNITDIR)/$${unit##*/}" && chmod 0644 "$(DESTDIR)$(SYSTEMDUNITDIR)/$${unit##*/}" && echo "$$unit -> $(DESTDIR)$(SYSTEMDUNITDIR)/$${unit##*/}" || exit 1; done

check: clean
	scan-build --html-title=wireguard-tools -maxloop 100 --view --keep-going $(MAKE) $(PROG)

all: $(PROG)
.DEFAULT_GOAL: all
.PHONY: clean install check FORCE

-include *.d
