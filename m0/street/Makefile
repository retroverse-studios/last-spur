# M0-2 test ROM: Redwater Main Street (SPEC.md, "M0: three test ROMs first").
#
# `make`         builds build/street.bin (plain 4K NTSC cartridge)
# `make test`    runs headless 6507 cycle-exact verification (262 lines, doors, mount/dismount)
# `make capture` renders PNG stills and street.gif via the TIA logger

DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600

all: build/street.bin

build/tables.inc: tools/tables.py
	@mkdir -p build
	python3 tools/tables.py $@

build/street.bin: src/street.asm build/tables.inc
	@mkdir -p build
	dasm src/street.asm -Isrc -Ibuild -I$(DASM_INC) -f3 -v0 -obuild/street.bin -lbuild/street.lst -sbuild/street.sym

test: build/street.bin
	python3 tools/street_test.py

capture: build/street.bin
	python3 tools/capture.py

clean:
	rm -rf build

.PHONY: all test capture clean
