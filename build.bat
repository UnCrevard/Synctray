@echo off
set "p=SyncTray.exe"
taskkill /f /im %p%
mingw32-make.exe
start /b %p%