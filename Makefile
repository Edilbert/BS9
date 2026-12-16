PREFIX ?= /usr/local
DESTDIR ?=
BINDIR ?= $(PREFIX)/bin

# Keep the native build compatible with both BSD make and GNU make.
WIN ?= n
EXT_y = .exe
COMPILER_y = x86_64-w64-mingw32-gcc
COMPILER_n = $(CC)
COMPILER_ = $(CC)
EXE = bs9$(EXT_$(WIN))
EXE2 = form9$(EXT_$(WIN))

all: $(EXE) $(EXE2)

$(EXE):	bs9.c
	$(COMPILER_$(WIN)) -Wall -Wextra -pedantic -std=c99 -O2 bs9.c -o $@ -lm -g

$(EXE2): form9.c
	$(COMPILER_$(WIN)) -Wall -Wextra -pedantic -std=c99 -O2 form9.c -o $@ -g

install: all
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 755 $(EXE) $(EXE2) "$(DESTDIR)$(BINDIR)"
	mandir="$(MANDIR)"; \
	if [ -z "$$mandir" ]; then \
		case "$$(uname -s)" in \
			OpenBSD|NetBSD) mandir="$(PREFIX)/man" ;; \
			*) mandir="$(PREFIX)/share/man" ;; \
		esac; \
	fi; \
	install -d "$(DESTDIR)$$mandir/man1" "$(DESTDIR)$$mandir/de/man1"; \
	install -m 644 man/bs9.1 "$(DESTDIR)$$mandir/man1/bs9.1"; \
	install -m 644 man/de/bs9.1 "$(DESTDIR)$$mandir/de/man1/bs9.1"

# Run "make syntax" as standard user to install VIM syntax file
syntax:
	mkdir -p ~/.vim/syntax
	cp 6809.vim ~/.vim/syntax

clean:
	rm -f $(EXE) $(EXE2)

dist: $(EXE) $(EXE2)
	zip bs9.zip $(EXE) $(EXE2) README.md

.PHONY: all install clean
