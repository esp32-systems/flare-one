include ../../../environment/system.make

BUILD = $(ROOTDIR)../build
LIB = $(ROOTDIR)components/

test:
	mkdir -p $(BUILD)
	$(CC) -O2 -Wall -DRUNTIME $(foreach p,common storage wd1770,-I$(LIB)$(p)/include) $(patsubst %,-I%,$(wildcard ../../../shared/systems/*/include ../../../shared/parts/*/include)) -o $(BUILD)/disktest disktest.c ../src/wd1770.c
	$(BUILD)/disktest

.PHONY: test
