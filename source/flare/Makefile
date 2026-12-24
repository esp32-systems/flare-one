include ../environment/system.make
APPNAME = flare
CPU_DEBUGGER = 1
ROMSOURCE ?= $(ROOTDIR)../software/flareone/roms
ROMFILE = $(ROOTDIR)../build/roms/flare.rom
RUNDEPS = $(CURDIR)/rom.c
include $(BUILDENVDIR)board.make

$(ROMFILE): $(ROOTDIR)scripts/getroms.py
	$(PYTHON) $(ROOTDIR)scripts/getroms.py $(ROMSOURCE) $@

$(CURDIR)/rom.c: $(ROMFILE)
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $< $@ flare_rom

prepare: $(CURDIR)/rom.c
