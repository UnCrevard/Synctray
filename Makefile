# Makefile pour Syncthing Tray (Win32 MinGW64)
# Compatible avec MSYS2, w64devkit, WinLibs et cross-compilation Linux (x86_64-w64-mingw32-gcc)

CC ?= gcc
WINDRES ?= windres

TARGET = SyncTray.exe

SRCS = main.c config.c syncthing_api.c tray.c ui_flyout.c ui_bubble.c
OBJS = $(SRCS:.c=.o) resource.o

CFLAGS = -O2 -Wall -Wextra -std=c99 -D_WIN32_WINNT=0x0601
LDFLAGS = -mwindows -s
LIBS = -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)
	@echo ========================================================
	@echo Compilation reussie : $(TARGET)
	@echo Taille binaire ultra-legere sans dependance externe !
	@echo ========================================================

%.o: %.c
	-taskkill /f /im $(TARGET)
	$(CC) $(CFLAGS) -c $< -o $@

resource.o: resource.rc app.manifest
	$(WINDRES) -i resource.rc -o resource.o

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
