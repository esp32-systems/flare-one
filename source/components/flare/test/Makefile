include ../../../environment/system.make

BUILD = $(ROOTDIR)../build
LIB = $(ROOTDIR)components/
PARTS = flare flareblit flaredsp flarevideo wd1770 z80
SOURCES = porttest.c $(foreach p,$(PARTS),$(wildcard $(LIB)$(p)/src/*.c))

test:
	mkdir -p $(BUILD)
	$(CC) -O2 -Wall -Wno-unused-function -Wno-unused-variable -DRUNTIME -I$(LIB)include $(foreach p,$(wildcard $(LIB)*/include),-I$(p)) $(patsubst %,-I%,$(wildcard ../../../shared/systems/*/include ../../../shared/parts/*/include)) -o $(BUILD)/porttest $(SOURCES) -lm
	$(BUILD)/porttest

.PHONY: test
