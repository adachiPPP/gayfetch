CC ?= cc
CLANG ?= clang
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
MUSL_TARGET ?= x86_64-pc-linux-musl
MUSL_SYSROOT ?= /usr/lib/musl
BIN = gayfetch
SRC = gayfetch.c

all: $(BIN)

$(BIN): $(SRC)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SRC)

static: $(SRC)
	$(CC) $(CFLAGS) $(LDFLAGS) -static -o $(BIN) $(SRC)

musl: $(SRC)
	musl-gcc $(CFLAGS) -static -o $(BIN) $(SRC)

musl-clang: $(SRC)
	$(CLANG) --target=$(MUSL_TARGET) --sysroot=$(MUSL_SYSROOT) \
		-fuse-ld=lld -static --rtlib=compiler-rt \
		$(CFLAGS) $(LDFLAGS) -o $(BIN) $(SRC)

install: $(BIN)
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(BIN) $(DESTDIR)$(PREFIX)/bin/$(BIN)

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/$(BIN)

clean:
	rm -f $(BIN)

.PHONY: all static musl musl-clang install uninstall clean
