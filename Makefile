FT8_LIB ?= ../ft8_lib
CFLAGS ?= -O2 -g
WARN = -Wall -Wextra -Wpedantic -Werror
COMPILE = $(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -fPIC
UPSTREAM = build/ft8/message.o build/ft8/text.o

.PHONY: all test clean
all: build/libjugo.so

build:
	mkdir -p $@

build/ft8/%.o: $(FT8_LIB)/ft8/%.c
	@mkdir -p $(@D)
	$(COMPILE) -D_DEFAULT_SOURCE -DHAVE_STPCPY -I$(FT8_LIB) -fvisibility=hidden -c $< -o $@

build/%.o: src/%.c include/jugo.h | build
	$(COMPILE) $(WARN) -Iinclude -I$(FT8_LIB) -c $< -o $@

build/libjugo.so: build/message.o $(UPSTREAM)
	$(CC) $(LDFLAGS) -shared -Wl,-z,defs -o $@ $^ -lm

build/test_%: tests/%.c include/jugo.h build/libjugo.so
	$(COMPILE) $(WARN) -UNDEBUG -Iinclude $< $(LDFLAGS) -Lbuild -ljugo -o $@

test: build/test_message build/test_decode
	LD_LIBRARY_PATH=build ./build/test_message
	LD_LIBRARY_PATH=build ./build/test_decode $(FT8_LIB)/test/wav/191111_110130.wav

clean:
	rm -rf build
