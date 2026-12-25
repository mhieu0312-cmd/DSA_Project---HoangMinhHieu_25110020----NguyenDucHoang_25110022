# Portable Makefile for Phase2_Week3 (Heninger et al. 2012 - Batch GCD)
# Compatible with Windows (MinGW GCC 16) and Ubuntu Linux (GCC 13.3.0)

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
    EXE         := .out
    RUN_PREFIX  := ./
endif

GCC_VER := $(shell $(CC) -dumpfullversion -dumpversion)

SELFTEST_BIN    := bigint_selftest$(EXE)
PAIRWISE_BIN    := rsa_pairwise_test$(EXE)
BATCH_TEST_BIN  := batch_gcd_test$(EXE)
BATCH_BENCH_BIN := batch_gcd_bench$(EXE)

OBJS := bigint.o rsa_dataset.o pairwise_gcd.o batch_gcd.o

.PHONY: all env bigint_selftest rsa_pairwise_test batch_gcd_test batch_gcd_bench test bench clean

all: env $(SELFTEST_BIN) $(PAIRWISE_BIN) $(BATCH_TEST_BIN) $(BATCH_BENCH_BIN)

env:
	@echo "=============================================================="
	@echo "OS       : $(DETECTED_OS)"
	@echo "Compiler : $(CC) $(GCC_VER)"
	@echo "Flags    : $(CFLAGS)"
	@echo "=============================================================="

bigint.o: bigint.c bigint.h
	$(CC) $(CFLAGS) -c bigint.c -o bigint.o

rsa_dataset.o: rsa_dataset.c rsa_dataset.h
	$(CC) $(CFLAGS) -c rsa_dataset.c -o rsa_dataset.o

pairwise_gcd.o: pairwise_gcd.c pairwise_gcd.h
	$(CC) $(CFLAGS) -c pairwise_gcd.c -o pairwise_gcd.o

batch_gcd.o: batch_gcd.c batch_gcd.h bigint.h
	$(CC) $(CFLAGS) -c batch_gcd.c -o batch_gcd.o

$(SELFTEST_BIN): bigint.c bigint.h
	$(CC) $(CFLAGS) -DBIGINT_SELFTEST_MAIN bigint.c -o $(SELFTEST_BIN) $(LDFLAGS)

$(PAIRWISE_BIN): rsa_pairwise_test.c rsa_dataset.o pairwise_gcd.o rsa_dataset.h pairwise_gcd.h
	$(CC) $(CFLAGS) rsa_pairwise_test.c rsa_dataset.o pairwise_gcd.o -o $(PAIRWISE_BIN) $(LDFLAGS)

$(BATCH_TEST_BIN): batch_gcd_test.c batch_gcd.o bigint.o rsa_dataset.o pairwise_gcd.o batch_gcd.h bigint.h rsa_dataset.h pairwise_gcd.h
	$(CC) $(CFLAGS) batch_gcd_test.c batch_gcd.o bigint.o rsa_dataset.o pairwise_gcd.o -o $(BATCH_TEST_BIN) $(LDFLAGS)

$(BATCH_BENCH_BIN): batch_gcd_bench.c batch_gcd.o bigint.o rsa_dataset.o pairwise_gcd.o batch_gcd.h bigint.h rsa_dataset.h pairwise_gcd.h ../Phase2_Week2/timer_portable.h
	$(CC) $(CFLAGS) -DBUILD_FLAGS="\"$(CFLAGS)\"" batch_gcd_bench.c batch_gcd.o bigint.o rsa_dataset.o pairwise_gcd.o -o $(BATCH_BENCH_BIN) $(LDFLAGS)

bigint_selftest: env $(SELFTEST_BIN)
	$(RUN_PREFIX)$(SELFTEST_BIN)

rsa_pairwise_test: env $(PAIRWISE_BIN)
	$(RUN_PREFIX)$(PAIRWISE_BIN)

batch_gcd_test: env $(BATCH_TEST_BIN)
	$(RUN_PREFIX)$(BATCH_TEST_BIN)

batch_gcd_bench: env $(BATCH_BENCH_BIN)
	$(RUN_PREFIX)$(BATCH_BENCH_BIN)

test: env $(SELFTEST_BIN) $(PAIRWISE_BIN) $(BATCH_TEST_BIN)
	@echo ">>> [1/3] Running bigint_selftest <<<"
	$(RUN_PREFIX)$(SELFTEST_BIN)
	@echo ">>> [2/3] Running rsa_pairwise_test <<<"
	$(RUN_PREFIX)$(PAIRWISE_BIN)
	@echo ">>> [3/3] Running batch_gcd_test <<<"
	$(RUN_PREFIX)$(BATCH_TEST_BIN)

bench: env $(BATCH_BENCH_BIN)
	$(RUN_PREFIX)$(BATCH_BENCH_BIN)

# Only remove object files and executables; NEVER remove .csv or .png files
clean:
	rm -f $(OBJS) $(SELFTEST_BIN) $(PAIRWISE_BIN) $(BATCH_TEST_BIN) $(BATCH_BENCH_BIN)
