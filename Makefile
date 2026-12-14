CC := qcc
CFLAGS ?= -Vgcc_ntox86_64 -O2 -Wall -Wextra
COMMON := src/detring.h

.PHONY: all clean check test

all: detring_resmgr detring_bench

detring_resmgr: src/detring_resmgr.c $(COMMON)
	$(CC) $(CFLAGS) -o $@ src/detring_resmgr.c

detring_bench: src/detring_bench.c $(COMMON)
	$(CC) $(CFLAGS) -o $@ src/detring_bench.c

check:
	@node scripts/validate_source.mjs

test: check
	@node --test test/*.test.mjs

clean:
	rm -f detring_resmgr detring_bench
