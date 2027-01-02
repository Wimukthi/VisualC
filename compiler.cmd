@echo off
setlocal
set "LLVMROOT=%CD%\build\compiler"
if exist build\compiler.path set /p LLVMROOT=<build\compiler.path
if not exist "%LLVMROOT%\bin\clang.exe" exit /b 1
set "PATH=%LLVMROOT%\bin;%SystemRoot%\System32;%SystemRoot%"
set "INCLUDE="
set "LIB="
set "BASE=-std=c17 -fno-trigraphs -Wno-trigraphs -fms-extensions -D_WIN32_WINNT=0x0A00 -DNTDDI_VERSION=0x0A000008 -D__USE_MINGW_ANSI_STDIO=0 -D_CRT_STDIO_LEGACY_WIDE_SPECIFIERS -Wno-macro-redefined -Wno-ignored-pragmas -I."
set "LIBS=-ldwmapi -lcomctl32 -lshell32 -luxtheme -lole32 -loleaut32 -lcomdlg32 -ladvapi32 -lgdi32 -lmsimg32 -lwindowscodecs -luuid"
set "WIN=-municode -mwindows %LIBS%"
if "%1"=="bootstrap" (
    clang %BASE% -O2 bootstrap.c build.c -o build\bootstrap.exe || exit /b 1
    exit /b 0
)
if "%2"=="unit" (
    clang %BASE% -Ibuild/%1 -Ibuild/%1/extra @build\%1\units.rsp -c "%3" -o "build\%1\obj\%4.o" || exit /b 1
    exit /b 0
)
if "%2"=="link" goto link
>build\includes.txt echo LLVM;%LLVMROOT%\resource18;%LLVMROOT%\include
if "%1"=="includePaths" exit /b 0
llvm-rc /I "%LLVMROOT%\include" /fo "build\%1\manifest.res" assets\manifest.rc || exit /b 1
set "IDEARGS="
set "EXTRAS="
if "%4"=="/DTEST_COUNTER" set "EXTRAS=-DTEST_COUNTER"
if "%2"=="ide" (
    clang %BASE% -O1 ide\generate.c -o build\%1\designer.exe || exit /b 1
    build\%1\designer.exe build\%1 || exit /b 1
    llvm-rc /C 65001 /I "build\%1" /I "%LLVMROOT%\include" /fo "build\%1\VisualC.res" assets\VisualC.rc || exit /b 1
    llvm-dlltool -m i386:x86-64 -d native\clang.def -l build\%1\clang.a || exit /b 1
    clang %BASE% -shared -O2 -Inative native\service.c build\%1\clang.a -o build\%1\semantic.dll || exit /b 1
    set "IDEARGS=-DIDE build.c build\%1\VisualC.res -lmsimg32 -lwinhttp -lbcrypt"
)
clang %BASE% -O2 -Ibuild\%1 -I%2 %EXTRAS% runtime.c %2\Main.c build\%1\manifest.res %IDEARGS% %WIN% -o build\%1\%3.exe
exit /b %errorlevel%
:link
if "%5"=="library" (
    if exist "build\%1\App.lib" del "build\%1\App.lib"
    llvm-ar rcs "build\%1\App.lib" @build\%1\link.rsp || exit /b 1
    exit /b 0
)
llvm-rc /fo "build\%1\manifest.res" assets\manifest.rc || exit /b 1
llvm-rc /fo "build\%1\app.res" "build\%1\app.rc" || exit /b 1
if "%4"=="sqlite" (
    llvm-dlltool -m i386:x86-64 -d native\sqlite.def -l build\%1\sqlite.a || exit /b 1
)
if "%5"=="dll" (
    clang @build\%1\link.rsp build\%1\app.res -shared "-Wl,--out-implib,build\%1\%3.lib" %LIBS% -o "build\%1\%3.dll" || exit /b 1
    exit /b 0
)
set "WIN=-municode -mwindows %LIBS%"
if "%5"=="console" set "WIN=-mconsole %LIBS%"
if "%5"=="wconsole" set "WIN=-municode -mconsole %LIBS%"
if "%5"=="service" set "WIN=-municode -mconsole %LIBS%"
clang @build\%1\link.rsp build\%1\manifest.res build\%1\app.res %WIN% -o build\%1\%3.exe
exit /b %errorlevel%
