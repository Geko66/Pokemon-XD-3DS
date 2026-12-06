# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors
# Host unit tests for source/core (portable C, no libctru).
# Uses the host compiler (gcc/clang), not devkitARM.
# -m32 is not used by default; run `make M32=1` to also check a 32-bit build
# (closer to ARM11 pointer size) when multilib is installed.

HOSTCC ?= cc
BUILD  := build
CFLAGS := -std=c11 -Wall -Wextra -Werror -O2 -I../source
ifeq ($(M32),1)
CFLAGS += -m32
endif

CORE_SRC := $(wildcard ../source/core/*.c)
TEST_SRC := test_core.c

.PHONY: all run clean

all: run

$(BUILD)/test_core: $(CORE_SRC) $(TEST_SRC) $(wildcard ../source/core/*.h)
	@mkdir -p $(BUILD)
	$(HOSTCC) $(CFLAGS) $(CORE_SRC) $(TEST_SRC) -o $@ -lm

run: $(BUILD)/test_core
	./$(BUILD)/test_core

clean:
	rm -rf $(BUILD)
