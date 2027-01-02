AM_CPPFLAGS=-I$(top_srcdir)/src
bin_PROGRAMS=growlnotify 
# this will be compile but not installed
check_PROGRAMS=GrowlServerHack GrowlServerHackNoFork

growlnotify_SOURCES=growlnotify.c ../src/libgrowl.c

GrowlServerHack_CFLAGS=$(LIBNOTIFY_CFLAGS)
GrowlServerHack_LDADD=$(LIBNOTIFY_LIBS)
GrowlServerHack_SOURCES=serverhack.c param.c ../src/libgrowl.c

# -D_NO_FORK: handle each connection in the server process, so the line
# number printed by --set-nu keeps counting across requests
GrowlServerHackNoFork_CPPFLAGS=-I$(top_srcdir)/src -D_NO_FORK
GrowlServerHackNoFork_CFLAGS=$(LIBNOTIFY_CFLAGS)
GrowlServerHackNoFork_LDADD=$(LIBNOTIFY_LIBS)
GrowlServerHackNoFork_SOURCES=serverhack.c param.c ../src/libgrowl.c
