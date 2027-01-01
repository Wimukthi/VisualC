@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
where cl.exe >nul 2>nul
if errorlevel 1 call toolchain.cmd
cl /nologo /W4 /WX /O2 /std:c17 /MT /Fobuild\makeicon.obj /Febuild\makeicon.exe assets\makeicon.c windowscodecs.lib ole32.lib uuid.lib || exit /b 1
build\makeicon.exe
