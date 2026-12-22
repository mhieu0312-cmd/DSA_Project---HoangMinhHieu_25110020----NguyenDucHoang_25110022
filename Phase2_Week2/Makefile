# Portable Makefile for Phase2_Week2 (Pornin 2020 - IACR ePrint 2020/972)
# Tested on Windows (MinGW GCC 16 / w64devkit) and Ubuntu Linux (GCC 13.3.0)

ifeq ($(origin CC),default)
    CC := gcc
endif
CFLAGS  := -std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L
LDFLAGS :=

ifeq ($(OS),Windows_NT)
    DETECTED_OS := Windows
    EXE         := .exe
    RUN_PREFIX  := ./
else
    DETECTED_OS := $(shell uname -s)
    EXE         :=
    RUN_PREFIX  := ./
endif

GCC_VER := $(shell $(CC) -dumpfullversion -dumpversion)

TEST_BIN  := pornin_test$(EXE)
BENCH_BIN := pornin_bench$(EXE)
CTZ_BINS  := gcd_ctz_bench_O0$(EXE) gcd_ctz_bench_O2$(EXE) gcd_ctz_bench_O3$(EXE)
CTZ_SRC   := gcd_ctz_bench.c ../Phase2_Week1/gcd.c ../Phase2_Week1/inputs.c

.PHONY: all env core test bench bench-ctz clean

all: env $(TEST_BIN) $(BENCH_BIN) $(CTZ_BINS)

env:
	@echo "=============================================================="
	@echo "OS       : $(DETECTED_OS)"
	@echo "Compiler : $(CC) $(GCC_VER)"
	@echo "Flags    : $(CFLAGS)"
	@echo "=============================================================="

core: env pornin_25519.o

pornin_25519.o: pornin_25519.c pornin_25519.h
	$(CC) $(CFLAGS) -c pornin_25519.c -o pornin_25519.o

$(TEST_BIN): pornin_test.c pornin_25519.o pornin_25519.h
	$(CC) $(CFLAGS) pornin_test.c pornin_25519.o -o $(TEST_BIN) $(LDFLAGS)

$(BENCH_BIN): pornin_bench.c pornin_25519.o pornin_25519.h timer_portable.h
	$(CC) $(CFLAGS) -DBUILD_FLAGS="\"$(CFLAGS)\"" pornin_bench.c pornin_25519.o -o $(BENCH_BIN) $(LDFLAGS)

# Same source, 3 optimization levels (-O0/-O2/-O3 placed after CFLAGS overrides -O3)
gcd_ctz_bench_%$(EXE): $(CTZ_SRC) timer_portable.h ../Phase2_Week1/gcd.h ../Phase2_Week1/inputs.h
	$(CC) $(CFLAGS) -$* $(CTZ_SRC) -o $@ $(LDFLAGS)

test: env $(TEST_BIN)
	$(RUN_PREFIX)$(TEST_BIN)

bench: env $(BENCH_BIN)
	$(RUN_PREFIX)$(BENCH_BIN)

bench-ctz: env $(CTZ_BINS)
	$(RUN_PREFIX)gcd_ctz_bench_O0$(EXE) gcd_ctz_bench_O0.csv
	$(RUN_PREFIX)gcd_ctz_bench_O2$(EXE) gcd_ctz_bench_O2.csv
	$(RUN_PREFIX)gcd_ctz_bench_O3$(EXE) gcd_ctz_bench_O3.csv

clean:
	rm -f pornin_25519.o $(TEST_BIN) $(BENCH_BIN) $(CTZ_BINS)
