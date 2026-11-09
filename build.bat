@echo off
echo ========================================================
echo   Compilation de Syncthing Tray (Win32 MinGW64 en C)
echo ========================================================

where gcc >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERREUR] GCC n'est pas trouve dans votre PATH.
    echo Installez MSYS2, w64devkit ou MinGW64.
    pause
    exit /b 1
)

echo [1/2] Compilation des ressources...
windres -i resource.rc -o resource.o

echo [2/2] Compilation du programme en C pur (SyncTray.exe)...
gcc -mwindows -O2 -s -o SyncTray.exe main.c config.c syncthing_api.c tray.c ui_flyout.c ui_bubble.c resource.o -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32

if %errorlevel% equ 0 (
    echo.
    echo [SUCCES] SyncTray.exe a ete genere avec succes !
    echo N'oubliez pas d'editer config.ini avec votre cle API Syncthing.
    echo.
) else (
    echo.
    echo [ERREUR] La compilation a echoue.
)

pause
