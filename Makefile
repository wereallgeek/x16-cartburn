# Build of the CX16 cartridge burn utility with KickC (https://gitlab.com/camelot/kickc).
#
#   make                      -> build/cx16-cartburn.prg
#   make KICKC=/path/kickc.sh -> if kickc is not in your PATH
#
# NOTE: the options below were NOT verified against a real KickC install (see README.md).
KICKC ?= kickc
SRC    = src/cx16-cartburn.c
OUT    = build

all: $(OUT)/cx16-cartburn.prg

$(OUT)/cx16-cartburn.prg: $(wildcard src/*.c) $(wildcard src/*.h) src/cx16-cartburn.ld
	mkdir -p $(OUT)
	$(KICKC) -t cx16 -Ocoalesce -odir $(OUT) $(SRC)

clean:
	rm -rf $(OUT)

.PHONY: all clean
