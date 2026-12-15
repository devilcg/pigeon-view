# pv_plane — Task B-T4.
# Host build is for the compile/smoke test only (make selftest). The real target
# is aarch64 Android (the goggle); cross-compile that with the NDK once B-H1 has
# filled in the native signatures.

CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra -std=c11
LDLIBS  ?= -ldl

.PHONY: all selftest check clean

all: pv_plane.o pv_decode.o

pv_plane.o: pv_plane.c pv_plane.h
	$(CC) $(CFLAGS) -c pv_plane.c -o pv_plane.o

pv_decode.o: pv_decode.c pv_decode.h
	$(CC) $(CFLAGS) -c pv_decode.c -o pv_decode.o

selftest: pv_plane.c pv_plane_selftest.c pv_plane.h
	$(CC) $(CFLAGS) pv_plane.c pv_plane_selftest.c -o pv_plane_selftest $(LDLIBS)

# B-T4 verification: it must compile clean and the smoke test must pass.
check: selftest
	./pv_plane_selftest

clean:
	rm -f pv_plane.o pv_decode.o pv_plane_selftest
