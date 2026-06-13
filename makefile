.POSIX: # POSIX Makefile, use make,gmake,pdpmake,bmake
.SUFFIXES:
.PHONY: all clean install check

PROJECT    =c-roman
VERSION    =1.0.0
CC         =$(TARGET_PREFIX)cc
CFLAGS     =-Wall -g3 -std=c99
PREFIX     =/usr/local
TOOLCHAINS =noarch
EXE        =$(HOMEDRIVE:C:=.exe)
DESTDIR    =$(HOMEDRIVE)
PROGS      =roman$(EXE) 

all: $(PROGS)
clean:
	rm -f $(PROGS)
install:
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m755 $(PROGS) $(DESTDIR)$(PREFIX)/bin
check:

roman$(EXE): roman.c
	$(CC) -o $@ roman.c $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) $(LIBS)
