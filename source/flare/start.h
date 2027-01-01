//
//      How a file is started from the command line : see shared/systems/common/runtime/arguments.c.
//
#define START_RULES ".fl1 : -load %p" , \
                    "* : -a %s"
