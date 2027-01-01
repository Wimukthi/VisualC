@echo off
setlocal
cd /d "%~dp0.."
if not exist build\seed\VisualC.exe call bootstrap.cmd || exit /b 1
set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=ISCC.exe"
"%ISCC%" /Qp installer\VisualC.iss || exit /b 1
build\compiler\bin\clang.exe -std=c17 -O2 installer\digest.c -lbcrypt -o build\digest.exe || exit /b 1
build\digest.exe || exit /b 1
type installer\output\VisualC.update
