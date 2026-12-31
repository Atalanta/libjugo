FT8_LIB ?= ../ft8_lib
PREFIX ?= /usr/local
CFLAGS ?= -O2 -g
WARN = -Wall -Wextra -Wpedantic -Werror
COMPILE = $(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -fPIC
UPSTREAM = $(addprefix build/ft8/,message.o text.o decode.o encode.o ldpc.o crc.o constants.o) \
           build/common/monitor.o build/fft/kiss_fft.o build/fft/kiss_fftr.o

ifeq ($(shell uname -s),Darwin)
LIBRARY = libjugo.dylib
SHARED = -dynamiclib -Wl,-install_name,@rpath/$(LIBRARY)
else
LIBRARY = libjugo.so
SHARED = -shared -Wl,-z,defs
endif

.PHONY: all test install clean
all: build/$(LIBRARY)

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

build/$(LIBRARY): build/message.o build/decode.o build/snr.o build/encode.o $(UPSTREAM)
	$(CC) $(LDFLAGS) $(SHARED) -o $@ $^ -lm

build/test_%: tests/%.c include/jugo.h build/$(LIBRARY)
	$(COMPILE) $(WARN) -UNDEBUG -Iinclude $< $(LDFLAGS) -Lbuild -Wl,-rpath,$(CURDIR)/build -ljugo -lm -o $@

test: build/test_message build/test_decode build/test_encode build/test_noise
	./build/test_message
	./build/test_decode $(FT8_LIB)/test/wav/191111_110130.wav
	./build/test_encode
	./build/test_noise

install: build/$(LIBRARY)
	install -d $(DESTDIR)$(PREFIX)/include $(DESTDIR)$(PREFIX)/lib
	install -m644 include/jugo.h $(DESTDIR)$(PREFIX)/include/
	install -m755 $< $(DESTDIR)$(PREFIX)/lib/
	install -d $(DESTDIR)$(PREFIX)/share/licenses/libjugo
	install -m644 LICENSE LICENSE.ft8_lib LICENSE.kissfft NOTICE $(DESTDIR)$(PREFIX)/share/licenses/libjugo/

clean:
	rm -rf build
