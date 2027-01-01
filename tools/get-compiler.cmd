@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
call :archive 20261215 compiler 3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797 || exit /b 1
call :archive 20240619 headers 810703594a7e3eea03385b5329c7ea3bd65f5e496b44cf1b68c17ff436d265e7 || exit /b 1
if not exist build\compiler mkdir build\compiler
tar.exe -xf build\compiler.zip --strip-components 1 -C build\compiler || exit /b 1
if not exist build\compiler\resource18 mkdir build\compiler\resource18
tar.exe -xf build\headers.zip --strip-components 5 -C build\compiler\resource18 "llvm-mingw-20240619-ucrt-x86_64/lib/clang/18/include/*" || exit /b 1
if not exist build\compiler\resource18\stdarg.h exit /b 1
build\compiler\bin\clang.exe --version
exit /b %errorlevel%
:archive
if not exist build\%2.zip curl.exe --proto "=https" --proto-redir "=https" -fLsS --retry 2 "https://github.com/mstorsjo/llvm-mingw/releases/download/%1/llvm-mingw-%1-ucrt-x86_64.zip" -o build\%2.zip || exit /b 1
certutil.exe -hashfile build\%2.zip SHA256 | findstr.exe /i /x "%3" >nul || (
  echo Invalid SHA-256 for build\%2.zip. Check the download before retrying.
  exit /b 1
)
exit /b 0
