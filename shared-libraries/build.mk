# build.mk: your rules. The Makefile includes this file, so CC and CFLAGS
# are already set, and make test builds whatever "all" names.
#
# Add each file you make to all with a line of its own, such as
#   all: libgreet.so.1
#
# TODO checkpoint 1: greet-pic.o, greet.c compiled again with -fPIC; then
#   libgreet.so.1 from it (-shared, with the soname libgreet.so.1); then
#   libgreet.so, a symbolic link to libgreet.so.1 (ln -sf): the name that
#   -lgreet looks for.
# TODO checkpoint 2: main-dyn from main.c, linked with -L. -lgreet and the
#   RUNPATH $ORIGIN (in a Makefile, write $$ORIGIN for $ORIGIN).
# TODO checkpoint 3: main-lazy, the same link as main-dyn plus -Wl,-z,lazy.
# TODO checkpoint 4: whereis from whereis.c, linked like main-dyn.
