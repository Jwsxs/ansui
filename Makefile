CC      ?= cc
CFLAGS  ?= -O2 -g
CFLAGS  += -std=c11 -Wall -Wextra -Wpedantic -Ilib
LDLIBS  += -lm

LIB_SRCS := $(wildcard lib/*.c) $(wildcard lib/int/*.c)
ifeq ($(shell uname -m),x86_64)
LIB_SRCS += $(wildcard lib/*.s)
endif

DEMOS := $(basename $(notdir $(wildcard demos/*.c)))

.PHONY: all demos test bench clean
all: demos

demos: $(addprefix build/,$(DEMOS))

build/%: demos/%.c $(LIB_SRCS) $(wildcard lib/*.h) $(wildcard lib/int/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) $< $(LIB_SRCS) -o $@ $(LDLIBS)

build/test_ansui: tests/test_ansui.c $(LIB_SRCS) $(wildcard lib/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) $< $(LIB_SRCS) -o $@ $(LDLIBS)

build/bench_pixels: bench/bench_pixels.c $(LIB_SRCS) $(wildcard lib/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) $< $(LIB_SRCS) -o $@ $(LDLIBS)

test: build/test_ansui
	./build/test_ansui

bench: build/bench_pixels
	./build/bench_pixels

clean:
	rm -rf build
