@echo off
rem Build and run the release signing tool from the repository root.
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
if not exist build\compiler\bin\clang.exe goto msvc
build\compiler\bin\clang.exe -std=c17 -O2 installer\digest.c -lbcrypt -lncrypt -o build\digest.exe || exit /b 1
goto run
:msvc
where cl.exe >nul 2>nul
if errorlevel 1 call .\toolchain.cmd || exit /b 1
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 installer\digest.c /Fobuild\digest.obj /Febuild\digest.exe bcrypt.lib ncrypt.lib || exit /b 1
:run
build\digest.exe %*
exit /b %errorlevel%
