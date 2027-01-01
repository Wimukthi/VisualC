@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if exist build\compiler.path goto bundled
if exist build\compiler\bin\clang.exe goto bundled
where cl.exe >nul 2>nul
if errorlevel 1 call .\toolchain.cmd
cl /nologo /std:c17 /W4 /WX /utf-8 /Fobuild\ bootstrap.c build.c /Febuild\bootstrap.exe || exit /b 1
goto generate
:bundled
call .\compiler.cmd bootstrap || exit /b 1
:generate
build\bootstrap.exe || exit /b 1
echo Built build\seed\VisualC.exe
