# M0-1 test ROM: The Horizon Ride (SPEC.md, "M0: three test ROMs first").
#
# `make`         builds build/ride.bin (plain 4K NTSC cartridge)
# `make test`    runs headless 6507 cycle-exact verification (262 lines, timings, state)
# `make capture` renders PNG stills and ride.gif via the TIA logger

DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600

all: build/ride.bin

build/tables.inc: tools/tables.py
	@mkdir -p build
	python3 tools/tables.py $@

build/ride.bin: src/ride.asm build/tables.inc
	@mkdir -p build
	dasm src/ride.asm -Isrc -Ibuild -I$(DASM_INC) -f3 -v0 -obuild/ride.bin -lbuild/ride.lst -sbuild/ride.sym

test: build/ride.bin
	python3 tools/ride_test.py

capture: build/ride.bin
	python3 tools/capture.py

clean:
	rm -rf build

.PHONY: all test capture clean
