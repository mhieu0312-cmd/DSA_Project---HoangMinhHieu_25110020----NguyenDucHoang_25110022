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

SELFTEST_BIN := bigint_selftest$(EXE)

# Upcoming targets for Steps 2-4 (unlocked as modules are added):
# PAIRWISE_BIN := rsa_pairwise_test$(EXE)
# BATCH_TEST   := batch_gcd_test$(EXE)
# BATCH_BENCH  := batch_gcd_bench$(EXE)

.PHONY: all env bigint_selftest clean

all: env bigint.o $(SELFTEST_BIN)

env:
	@echo "=============================================================="
	@echo "OS       : $(DETECTED_OS)"
	@echo "Compiler : $(CC) $(GCC_VER)"
	@echo "Flags    : $(CFLAGS)"
	@echo "=============================================================="

bigint.o: bigint.c bigint.h
	$(CC) $(CFLAGS) -c bigint.c -o bigint.o

$(SELFTEST_BIN): bigint.c bigint.h
	$(CC) $(CFLAGS) -DBIGINT_SELFTEST_MAIN bigint.c -o $(SELFTEST_BIN) $(LDFLAGS)

bigint_selftest: env $(SELFTEST_BIN)
	$(RUN_PREFIX)$(SELFTEST_BIN)

# --- Upcoming targets (Steps 2-4) ---
# rsa_pairwise_test: env $(PAIRWISE_BIN)
# 	$(RUN_PREFIX)$(PAIRWISE_BIN)
#
# batch_gcd_test: env $(BATCH_TEST)
# 	$(RUN_PREFIX)$(BATCH_TEST)
#
# batch_gcd_bench: env $(BATCH_BENCH)
# 	$(RUN_PREFIX)$(BATCH_BENCH)

# Only remove object files and executables; NEVER remove .csv or .png files
clean:
	rm -f bigint.o $(SELFTEST_BIN)
