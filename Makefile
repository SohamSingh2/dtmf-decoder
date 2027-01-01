CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wno-unused-function

.PHONY: all test sweep size clean
all: build/dtmf

build/dtmf: src/dtmf.c src/dtmf.h tools/dtmf_cli.c tests/signal.h | build
	$(CC) $(CFLAGS) src/dtmf.c tools/dtmf_cli.c -lm -o $@
build/test: src/dtmf.c src/dtmf.h tests/test_dtmf.c tests/signal.h | build
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-sanitize-recover=all src/dtmf.c tests/test_dtmf.c -lm -o $@
build/sweep: src/dtmf.c src/dtmf.h tests/noise_sweep.c tests/signal.h | build
	$(CC) $(CFLAGS) src/dtmf.c tests/noise_sweep.c -lm -o $@
build:
	mkdir -p build

test: build/test build/dtmf
	./build/test
	sh tests/test_cli.sh

sweep: build/sweep
	./build/sweep | tee docs/noise.csv

# Flash used on an ARM Cortex-M0. Needs gcc-arm-none-eabi.
size: | build
	arm-none-eabi-gcc -mcpu=cortex-m0 -mthumb -Os -ffreestanding -std=c11 -c src/dtmf.c -o build/dtmf_m0.o
	arm-none-eabi-size build/dtmf_m0.o

clean:
	rm -rf build
