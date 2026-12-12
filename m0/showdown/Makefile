# M0-3 test ROM: High Noon Showdown (SPEC.md, "M0: three test ROMs first").
#
# `make`         builds build/showdown.bin (plain 4K NTSC cartridge)
# `make test`    runs headless 6507 cycle-exact verification (262 lines, duel states, TIA audio)
# `make capture` renders PNG stills and showdown.gif via the TIA logger

DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600

all: build/showdown.bin

build/tables.inc: tools/tables.py
	@mkdir -p build
	python3 tools/tables.py $@

build/showdown.bin: src/showdown.asm build/tables.inc
	@mkdir -p build
	dasm src/showdown.asm -Isrc -Ibuild -I$(DASM_INC) -f3 -v0 -obuild/showdown.bin -lbuild/showdown.lst -sbuild/showdown.sym

test: build/showdown.bin
	python3 tools/showdown_test.py

capture: build/showdown.bin
	python3 tools/capture.py

clean:
	rm -rf build

.PHONY: all test capture clean
