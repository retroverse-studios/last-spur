# Last Spur — M5 3E Cartridge Makefile (64K 3E, 32 slices x 2K)

DASM     := dasm
DASM_INC := /opt/homebrew/Cellar/dasm/2.20.17/machines/atari2600
PYTHON   := python3

KIT_DIR  := ../kit
GEN_DIR  := build/gen
ROM      := build/lastspur.bin
LST      := build/lastspur.lst
SYM      := build/lastspur.sym

GEN_FILES := $(GEN_DIR)/font.inc $(GEN_DIR)/basin_tables.inc $(GEN_DIR)/ride_tables.inc $(GEN_DIR)/title_tables.inc $(GEN_DIR)/street_tables.inc $(GEN_DIR)/show_tables.inc $(GEN_DIR)/art0_tables.inc $(GEN_DIR)/art1_tables.inc $(GEN_DIR)/art2_tables.inc $(GEN_DIR)/art3_tables.inc
SRC_FILES := $(wildcard src/*.asm src/*.inc)

.PHONY: all clean test capture

all: $(ROM)

$(GEN_DIR)/font.inc: $(KIT_DIR)/tools/make_font.py
	@mkdir -p $(GEN_DIR)
	$(PYTHON) $(KIT_DIR)/tools/make_font.py $@

$(GEN_DIR)/basin_tables.inc $(GEN_DIR)/ride_tables.inc $(GEN_DIR)/title_tables.inc $(GEN_DIR)/street_tables.inc $(GEN_DIR)/show_tables.inc: tools/gen_tables.py ../model/basin.py ../model/game.py
	@mkdir -p $(GEN_DIR)
	$(PYTHON) tools/gen_tables.py $(GEN_DIR)

$(GEN_DIR)/art0_tables.inc $(GEN_DIR)/art1_tables.inc $(GEN_DIR)/art2_tables.inc $(GEN_DIR)/art3_tables.inc: tools/gen_story_art.py
	@mkdir -p $(GEN_DIR)
	$(PYTHON) tools/gen_story_art.py $(GEN_DIR)

$(ROM): $(SRC_FILES) $(GEN_FILES)
	@mkdir -p build
	$(DASM) src/main.asm -f3 -v2 \
		-I$(DASM_INC) -I$(KIT_DIR)/src -I$(GEN_DIR) -Isrc \
		-o$(ROM) -l$(LST) -s$(SYM)
	@size=$$(wc -c < $(ROM) | tr -d ' '); \
	if [ "$$size" -ne 65536 ]; then \
		echo "ERROR: expected 65536 bytes, got $$size"; exit 1; \
	fi; \
	echo "Built $(ROM) ($$size bytes, 3E 64K)"

test: $(ROM)
	$(PYTHON) tests/test_m2.py
	$(PYTHON) tests/test_m3.py
	$(PYTHON) tests/test_m4.py
	$(PYTHON) tests/test_m5.py
	$(PYTHON) tests/test_m6.py
	$(PYTHON) tests/test_m7.py

capture: $(ROM)
	$(PYTHON) tools/capture.py

clean:
	rm -rf build
