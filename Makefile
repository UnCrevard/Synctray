# Makefile pour Syncthing Tray (Win32 MinGW64)
# Compatible avec MSYS2, w64devkit, WinLibs et cross-compilation Linux (x86_64-w64-mingw32-gcc)

CC ?= gcc
WINDRES ?= windres

TARGET = SyncTray.exe

SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o) resource.o

CFLAGS = -O2 -Wall -Wextra -std=c99 -D_WIN32_WINNT=0x0601
LDFLAGS = -mwindows -s -static
LIBS = -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

resource.o: resource.rc app.manifest
	$(WINDRES) -i resource.rc -o resource.o

clean:
	@echo $(OBJS) $(TARGET)

.PHONY: all clean
