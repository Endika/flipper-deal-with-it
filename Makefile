PROJECT_NAME = deal_with_it

FAP_APPID = flipper_deal_with_it

# Local override: create a gitignored `local.mk` with your real path, e.g.
#   FLIPPER_FIRMWARE_PATH = /home/you/flipperzero-firmware
# The committed default below is a placeholder on purpose — never commit a real path.
-include local.mk
FLIPPER_FIRMWARE_PATH ?= <Path>/flipperzero-firmware

PWD = $(shell pwd)

ifeq ($(origin CC),default)
CC = gcc
endif
CFLAGS = -Wall -Wextra -Werror -std=c11 -I.
BUILD = build

.PHONY: all help test test-bins prepare fap clean clean_firmware format format-check linter

all: test

help:
	@echo "Targets for $(PROJECT_NAME):"
	@echo "  make test           - Build and run host unit tests (domain logic)"
	@echo "  make test-bins      - Build the unit tests without running them"
	@echo "  make prepare        - Symlink app into firmware applications_user"
	@echo "  make fap            - Clean firmware build + compile .fap"
	@echo "  make format         - clang-format"
	@echo "  make format-check   - clang-format dry run (CI)"
	@echo "  make linter         - cppcheck"
	@echo "  make clean          - Remove build/"
	@echo "  make clean_firmware - rm firmware build dir"

# --- host tests ---
TEST_BINS = $(BUILD)/tests/domain/test_dwi_text $(BUILD)/tests/domain/test_dwi_corpus \
	$(BUILD)/tests/domain/test_dwi_layout $(BUILD)/tests/domain/test_dwi_entropy \
	$(BUILD)/tests/domain/test_dwi_progress $(BUILD)/tests/domain/test_dwi_reveal \
	$(BUILD)/tests/domain/test_dwi_drop $(BUILD)/tests/domain/test_dwi_rssi \
	$(BUILD)/tests/persistence/test_dwi_corpus_store $(BUILD)/tests/persistence/test_dwi_settings \
	$(BUILD)/tests/assets/test_corpus_files

$(BUILD)/tests/domain/test_dwi_text: $(BUILD)/src/domain/dwi_text.o
$(BUILD)/tests/domain/test_dwi_corpus: $(BUILD)/src/domain/dwi_corpus.o $(BUILD)/src/domain/dwi_text.o
$(BUILD)/tests/domain/test_dwi_layout: $(BUILD)/src/domain/dwi_layout.o
$(BUILD)/tests/domain/test_dwi_entropy: $(BUILD)/src/domain/dwi_entropy.o
$(BUILD)/tests/domain/test_dwi_progress: $(BUILD)/src/domain/dwi_progress.o
$(BUILD)/tests/domain/test_dwi_reveal: $(BUILD)/src/domain/dwi_reveal.o
$(BUILD)/tests/domain/test_dwi_drop: $(BUILD)/src/domain/dwi_drop.o
$(BUILD)/tests/domain/test_dwi_rssi: $(BUILD)/src/domain/dwi_rssi.o
$(BUILD)/tests/persistence/test_dwi_corpus_store: $(BUILD)/src/persistence/dwi_corpus_store.o \
	$(BUILD)/src/domain/dwi_corpus.o $(BUILD)/src/domain/dwi_text.o

$(BUILD)/tests/persistence/test_dwi_settings: $(BUILD)/src/persistence/dwi_settings.o

$(BUILD)/tests/assets/test_corpus_files: $(BUILD)/src/persistence/dwi_corpus_store.o \
	$(BUILD)/src/domain/dwi_layout.o \
	$(BUILD)/src/domain/dwi_corpus.o $(BUILD)/src/domain/dwi_text.o

test: test-bins
	@for t in $(TEST_BINS); do ./$$t || exit 1; done
test-bins: $(TEST_BINS)

$(BUILD)/tests/%: $(BUILD)/tests/%.o
	$(CC) $(CFLAGS) -o $@ $^
$(BUILD)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@
.SECONDARY:
-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)

# --- format / lint ---
FORMAT_FILES := $(shell git ls-files '*.c' '*.h' 2>/dev/null)
LINT_FILES := $(shell git ls-files '*.c' 2>/dev/null)
format:
	clang-format -i $(FORMAT_FILES)
format-check:
	clang-format --dry-run --Werror $(FORMAT_FILES)

linter:
	cppcheck --enable=all --check-level=exhaustive --error-exitcode=1 --inline-suppr -I. \
		--suppress=missingIncludeSystem \
		--suppress=unusedFunction:src/app/dwi_app.c \
		--suppress=nullPointerOutOfMemory:src/platform/* \
		--suppress=nullPointerOutOfMemory:src/app/* \
		$(LINT_FILES)

prepare:
	@if [ -d "$(FLIPPER_FIRMWARE_PATH)" ]; then \
		mkdir -p $(FLIPPER_FIRMWARE_PATH)/applications_user; \
		ln -sfn $(PWD) $(FLIPPER_FIRMWARE_PATH)/applications_user/$(PROJECT_NAME); \
		echo "Linked to $(FLIPPER_FIRMWARE_PATH)/applications_user/$(PROJECT_NAME)"; \
	else \
		echo "Firmware not found at $(FLIPPER_FIRMWARE_PATH)"; \
	fi

clean_firmware:
	@if [ -d "$(FLIPPER_FIRMWARE_PATH)/build" ]; then \
		rm -rf $(FLIPPER_FIRMWARE_PATH)/build; \
	fi

fap: prepare clean_firmware clean
	@if [ -d "$(FLIPPER_FIRMWARE_PATH)" ]; then \
		cd $(FLIPPER_FIRMWARE_PATH) && ./fbt fap_$(FAP_APPID); \
	fi

clean:
	rm -rf $(BUILD)
