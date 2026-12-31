FT8_LIB ?= ../ft8_lib
PREFIX ?= /usr/local
CFLAGS ?= -O2 -g
WARN = -Wall -Wextra -Wpedantic -Werror
COMPILE = $(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -fPIC
UPSTREAM = $(addprefix build/ft8/,message.o text.o decode.o encode.o ldpc.o crc.o constants.o) \
           build/common/monitor.o build/fft/kiss_fft.o build/fft/kiss_fftr.o

.PHONY: all test install clean
all: build/libjugo.so

build:
	mkdir -p $@

build/%.o: $(FT8_LIB)/%.c
	@mkdir -p $(@D)
	$(COMPILE) -D_DEFAULT_SOURCE -DHAVE_STPCPY '-DLOG_PRINTF(...)=((void)0)' \
	    -I$(FT8_LIB) -fvisibility=hidden -c $< -o $@

build/%.o: src/%.c include/jugo.h | build
	$(COMPILE) $(WARN) -Iinclude -I$(FT8_LIB) -c $< -o $@

build/decode.o build/snr.o: src/snr.h
build/decode.o build/encode.o: src/audio.h

build/libjugo.so: build/message.o build/decode.o build/snr.o build/encode.o $(UPSTREAM)
	$(CC) $(LDFLAGS) -shared -Wl,-z,defs -o $@ $^ -lm

build/test_%: tests/%.c include/jugo.h build/libjugo.so
	$(COMPILE) $(WARN) -UNDEBUG -Iinclude $< $(LDFLAGS) -Lbuild -ljugo -lm -o $@

test: build/test_message build/test_decode build/test_encode build/test_noise
	LD_LIBRARY_PATH=build ./build/test_message
	LD_LIBRARY_PATH=build ./build/test_decode $(FT8_LIB)/test/wav/191111_110130.wav
	LD_LIBRARY_PATH=build ./build/test_encode
	LD_LIBRARY_PATH=build ./build/test_noise

install: build/libjugo.so
	install -Dm644 include/jugo.h $(DESTDIR)$(PREFIX)/include/jugo.h
	install -Dm755 $< $(DESTDIR)$(PREFIX)/lib/libjugo.so
	install -d $(DESTDIR)$(PREFIX)/share/licenses/libjugo
	install -m644 LICENSE LICENSE.ft8_lib LICENSE.kissfft NOTICE $(DESTDIR)$(PREFIX)/share/licenses/libjugo/

clean:
	rm -rf build
