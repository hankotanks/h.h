OUT := h.h

ifeq ($(OS),Windows_NT)
	CC := gcc
else
	CC ?= gcc
endif

PROJECT_ROOT := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

CFLAGS := -ggdb3 -std=c99 -Wall -Wextra -Wconversion -Wpedantic -I$(PROJECT_ROOT) -DPROJECT_ROOT=\"$(PROJECT_ROOT)\"

RUN ?=
SANITIZE ?=

ifeq ($(OS),Windows_NT)
    SUF := .exe
else
    SUF :=
endif

TESTS_DIR := $(PROJECT_ROOT)tests
TESTS := $(wildcard $(TESTS_DIR)/*.c)

HEADERS_DIR := $(PROJECT_ROOT)include
HEADERS := $(wildcard $(HEADERS_DIR)/*.h)

$(TESTS_DIR)/%$(SUF): $(TESTS_DIR)/%.c h.h
	@$(CC) $(CFLAGS) $(SANITIZE) $< -o $@ 
	@echo "[$(notdir $@)] started"
	@$(RUN) $@
	@echo "[$(notdir $@)] exited with code $$?"
	@$(RM) $@

$(OUT): $(OUT).m4 $(HEADERS)
	m4 $< > $@

test: $(addsuffix $(SUF),$(basename $(TESTS))) $(OUT)

memcheck:
	@$(MAKE) --no-print-directory test RUN="valgrind -q --error-exitcode=1 --leak-check=full --errors-for-leak-kinds=definite,indirect"

sanitize:
	@$(MAKE) --no-print-directory test CC=clang SANITIZE="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"

all: $(OUT)

.PHONY: all test memcheck sanitize
