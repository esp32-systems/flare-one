include ../../../environment/system.make

BUILD = $(ROOTDIR)../build
LIB = $(ROOTDIR)components/
SOURCES = blittest.c slow.c $(LIB)flareblit/src/flareblit.c $(LIB)flare/src/flare_memory.c $(LIB)z80/src/z80.c

test:
	mkdir -p $(BUILD)
	$(CC) -O2 -Wall -Wno-unused-function -Wno-unused-variable -DRUNTIME $(foreach p,common flare flareblit z80,-I$(LIB)$(p)/include) $(patsubst %,-I%,$(wildcard ../../../shared/systems/*/include ../../../shared/parts/*/include)) -o $(BUILD)/blittest $(SOURCES)
	$(BUILD)/blittest

.PHONY: test
