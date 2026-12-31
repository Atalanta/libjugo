FT8_LIB ?= ../ft8_lib
CFLAGS ?= -O2 -g
WARN = -Wall -Wextra -Wpedantic -Werror
COMPILE = $(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -fPIC

.PHONY: all test clean
all: build/libjugo.so

build:
	mkdir -p $@

build/test_message: tests/message.c include/jugo.h | build
	$(COMPILE) $(WARN) -Iinclude $< $(LDFLAGS) -Lbuild -ljugo -o $@

test: build/test_message
	LD_LIBRARY_PATH=build ./build/test_message

clean:
	rm -rf build
