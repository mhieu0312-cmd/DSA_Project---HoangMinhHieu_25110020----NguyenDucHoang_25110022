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

TEST_BIN      := pornin_test$(EXE)
BENCH_BIN     := pornin_bench$(EXE)
GCD_BENCH_BIN := gcd_ctz_bench$(EXE)

WEEK1_SRCS    := ../Phase2_Week1/gcd.c ../Phase2_Week1/inputs.c
WEEK1_HDRS    := ../Phase2_Week1/gcd.h ../Phase2_Week1/inputs.h

.PHONY: all env core test bench gcd-bench clean

all: env $(TEST_BIN) $(BENCH_BIN) $(GCD_BENCH_BIN)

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

$(GCD_BENCH_BIN): gcd_ctz_bench.c $(WEEK1_SRCS) $(WEEK1_HDRS) timer_portable.h
	$(CC) $(CFLAGS) gcd_ctz_bench.c $(WEEK1_SRCS) -o $(GCD_BENCH_BIN) $(LDFLAGS)

test: env $(TEST_BIN)
	$(RUN_PREFIX)$(TEST_BIN)

bench: env $(BENCH_BIN)
	$(RUN_PREFIX)$(BENCH_BIN)

gcd-bench: env $(GCD_BENCH_BIN)
	$(RUN_PREFIX)$(GCD_BENCH_BIN)

clean:
	rm -f pornin_25519.o $(TEST_BIN) $(BENCH_BIN) $(GCD_BENCH_BIN)
