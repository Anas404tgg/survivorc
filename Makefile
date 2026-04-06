CC := gcc
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -I./src
SRC := $(wildcard src/*.c)
TARGET := game.exe
LDFLAGS := -lraylib -lopengl32 -lgdi32 -lwinmm -lm

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

clean:
ifeq ($(OS),Windows_NT)
	if exist $(TARGET) del /Q $(TARGET)
else
	rm -f $(TARGET)
endif

.PHONY: all clean
