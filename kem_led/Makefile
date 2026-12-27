# Override CROSS to match the toolchain you build buttons/swarm2 with.
CROSS  ?= arm-linux-gnueabi-
CFLAGS ?= -O2 -std=gnu99 -Wall -Wextra

ledctl: ledctl.c kem_led.c kem_led.h
	$(CROSS)gcc $(CFLAGS) -march=armv5te -marm -mfloat-abi=soft -static -o $@ ledctl.c kem_led.c

test: test_kem_led.c test_twinkle.c test_swarm.c ledctl.c kem_led.c kem_led.h
	cc $(CFLAGS) -g -o test_kem_led test_kem_led.c
	./test_kem_led
	cc $(CFLAGS) -g -o test_twinkle test_twinkle.c kem_led.c
	./test_twinkle
	cc $(CFLAGS) -g -o test_swarm test_swarm.c
	./test_swarm

clean:
	rm -f ledctl test_kem_led test_twinkle test_swarm

.PHONY: test clean
