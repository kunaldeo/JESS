CC=gcc
CFLAGS=-Wall -O3 -std=c99
LIBS=-lSDL2 -lm

# Try to find SDL2 via pkg-config first
SDL2_CFLAGS=$(shell pkg-config --cflags sdl2 2>/dev/null)
SDL2_LIBS=$(shell pkg-config --libs sdl2 2>/dev/null)

# If pkg-config fails, try common paths
ifeq ($(SDL2_CFLAGS),)
    ifeq ($(shell uname),Darwin)
        # macOS - try Homebrew paths
        SDL2_CFLAGS=-I/opt/homebrew/include/SDL2 -I/usr/local/include/SDL2
        SDL2_LIBS=-L/opt/homebrew/lib -L/usr/local/lib -lSDL2 -lm
    else
        # Linux
        SDL2_CFLAGS=-I/usr/include/SDL2
        SDL2_LIBS=-lSDL2 -lm
    endif
endif

TARGET=jess_standalone
SOURCE=standalone_jess.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -o $(TARGET) $(SOURCE) $(SDL2_LIBS)

clean:
	rm -f $(TARGET)

install-deps-macos:
	brew install sdl2

install-deps-ubuntu:
	sudo apt-get update
	sudo apt-get install libsdl2-dev

install-deps-fedora:
	sudo dnf install SDL2-devel

.PHONY: all clean install-deps-macos install-deps-ubuntu install-deps-fedora