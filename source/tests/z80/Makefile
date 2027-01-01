#
#       make            ZEXDOC and ZEXALL, on the PC. ZEX is where zexdoc.com and zexall.com are,
#                       as they aren't kept here.
#
include ../../environment/system.make

BUILD = $(ROOTDIR)../build
LIB = $(ROOTDIR)components/
ZEX ?= ../../../../spectrum-next/source/tests/z80/build

test:
	mkdir -p $(BUILD)
	$(CC) -O2 -Wall -Wno-unused-function -DRUNTIME $(foreach p,common flare z80,-I$(LIB)$(p)/include) $(patsubst %,-I%,$(wildcard ../../shared/systems/*/include ../../shared/parts/*/include)) -o $(BUILD)/zex zex.c $(LIB)flare/src/flare_memory.c $(LIB)z80/src/z80.c
	$(BUILD)/zex $(ZEX)/zexdoc.com >$(BUILD)/zexdoc.log & $(BUILD)/zex $(ZEX)/zexall.com >$(BUILD)/zexall.log ; wait
	grep -c OK $(BUILD)/zexdoc.log $(BUILD)/zexall.log
	! grep -i error $(BUILD)/zexdoc.log $(BUILD)/zexall.log

build compile emulator clean:

.PHONY: test build compile emulator clean
