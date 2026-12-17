CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2
FLAGS = -std=c11 -Ivendor/lua -Isrc -Ibuild $(CFLAGS)
CORE = src/engine.c src/render.c $(wildcard vendor/lua/*.c)
HEADERS = build/script.h $(wildcard src/*.h vendor/lua/*.h)
SDL_FLAGS ?= $(shell pkg-config --cflags --libs sdl2)
WIN_CC ?= i686-w64-mingw32-gcc
WIN_SDL ?= /usr/i686-w64-mingw32
EMCC ?= emcc
.PHONY: all run test clean web windows sanitize smoke
all: build/cinder
build:
	mkdir -p build
build/script.h: game/run.lua tools/embed.py | build
	$(PYTHON) tools/embed.py $< $@
build/cinder: src/native.c $(CORE) $(HEADERS)
	$(CC) $(FLAGS) $(CORE) $< $(SDL_FLAGS) -lm -o $@
run: build/cinder
	./build/cinder
smoke: build/cinder
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/cinder --smoke
build/test: tests/test.c $(CORE) $(HEADERS)
	$(CC) $(FLAGS) $(CORE) $< -lm -o $@
test: build/test
	./build/test
sanitize: build/script.h
	$(CC) $(FLAGS) -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined $(CORE) tests/test.c -lm -o build/check
	./build/check
windows: build/win/CinderRun.exe
	cp $(WIN_SDL)/bin/SDL2.dll vendor/*-LICENSE.txt build/win/
build/win/CinderRun.exe: src/native.c $(CORE) $(HEADERS)
	mkdir -p build/win
	$(WIN_CC) $(FLAGS) -I$(WIN_SDL)/include/SDL2 $(CORE) $< $(WIN_SDL)/lib/libSDL2.dll.a -lm -Wl,--subsystem,windows -o $@
web: build/CinderRun.html
build/CinderRun.html: web/shell.html $(CORE) $(HEADERS)
	$(EMCC) $(FLAGS) $(CORE) -lm --no-entry -sMINIFY_HTML=0 -sSINGLE_FILE=1 -sENVIRONMENT=web \
	  -sEXPORTED_FUNCTIONS=_boot,_tick,_frame,_mode,_high,_tone,_samples \
	  --shell-file web/shell.html -o $@
clean:
	rm -rf build
