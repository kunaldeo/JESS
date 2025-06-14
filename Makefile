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

# Modular JESS targets
TARGET_MODULAR=jess
SOURCES_MODULAR=main.c jess_globals.c jess_config.c jess_audio.c jess_graphics.c jess_input.c jess_render.c jess_effects.c
OBJECTS_MODULAR=$(SOURCES_MODULAR:.c=.o)

# Original standalone target
TARGET_STANDALONE=jess_standalone
SOURCE_STANDALONE=standalone_jess.c

# Default target is the modular version
all: $(TARGET_MODULAR)

# Modular build
$(TARGET_MODULAR): $(OBJECTS_MODULAR)
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -o $(TARGET_MODULAR) $(OBJECTS_MODULAR) $(SDL2_LIBS)

# Individual object files
%.o: %.c
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -c $< -o $@

# Original standalone build (for comparison/backup)
$(TARGET_STANDALONE): $(SOURCE_STANDALONE)
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -o $(TARGET_STANDALONE) $(SOURCE_STANDALONE) $(SDL2_LIBS)

# Build both versions
both: $(TARGET_MODULAR) $(TARGET_STANDALONE)

clean:
	rm -f $(TARGET_MODULAR) $(TARGET_STANDALONE) $(OBJECTS_MODULAR)

install-deps-macos:
	brew install sdl2

install-deps-ubuntu:
	sudo apt-get update
	sudo apt-get install libsdl2-dev

install-deps-fedora:
	sudo dnf install SDL2-devel

.PHONY: all clean install-deps-macos install-deps-ubuntu install-deps-fedora