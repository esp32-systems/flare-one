# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Top level makefile : builds or cleans every application and test
#       Date :      11th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#		make / make build 	compile every app for the board
#		make clean 			remove every app's build directory
#		make list 			show the apps that will be processed
#		make emulators		build every app for the PC (SDL3), into build/<app>
#		make test 			every test that runs on the PC, at once. See documents/development/tests.md
#
# *******************************************************************************************

APPS := $(patsubst %/Makefile,%,$(wildcard source/flare/Makefile source/tests/*/Makefile))

TESTS := $(patsubst %/Makefile,%,$(wildcard source/components/*/test/Makefile))

.PHONY: build compile clean list emulators test pictures $(TESTS)

build compile clean:
	@for app in $(APPS); do \
		echo "==== $$app : $@ ====" ; \
		$(MAKE) -C $$app $(if $(filter build,$@),compile,$@) || exit 1; \
	done

emulators:
	@for app in $(APPS); do \
		echo "==== $$app : emulator ====" ; \
		$(MAKE) -C $$app emulator || exit 1; \
	done

list:
	@for app in $(APPS); do echo $$app; done

test: $(TESTS) pictures

$(TESTS):
	@$(MAKE) -s -C $@ test

pictures:
	@$(MAKE) -s -C source/flare emulator > /dev/null
	@test -f build/hitch.fl1 || python3 source/scripts/buildfl1.py
	@python3 source/tests/pictures/pictures.py
