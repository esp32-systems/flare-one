include ../../../environment/system.make

BUILD = $(ROOTDIR)../build
SOURCES = waits.c ../src/z80.c

test:
	mkdir -p $(BUILD)
	$(CC) -O1 -Wall -Wno-unused-function -Wno-unused-variable -I../include -o $(BUILD)/z80waits $(SOURCES)
	$(BUILD)/z80waits

.PHONY: test
