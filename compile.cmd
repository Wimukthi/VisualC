@echo off
setlocal
if exist build\compiler.path goto bundled
if exist build\compiler\bin\clang.exe goto bundled
where cl.exe >nul 2>nul
if errorlevel 1 call .\toolchain.cmd || exit /b 1
if "%1"=="includePaths" goto includes
if "%2"=="workspace" goto workspace
set "DBGFLAGS="
set "ICONRES="
if "%2"=="ide" (

    set "ICONRES=build\%1\VisualC.res"
    cl /nologo /utf-8 /std:c17 /MT /O2 /Fobuild\%1\designer.obj /Febuild\%1\designer.exe ide\generate.c || exit /b 1
    build\%1\designer.exe build\%1 || exit /b 1
    rc.exe /nologo /c65001 /i "build\%1" /fo "build\%1\VisualC.res" assets\VisualC.rc || exit /b 1
    call :includes
    lib /nologo /machine:x64 /def:native\clang.def /out:build\%1\clang.lib || exit /b 1
    cl /nologo /std:c17 /utf-8 /O2 /MT /W4 /WX /LD /Inative native\service.c build\%1\clang.lib /Fobuild\%1\ /Febuild\%1\semantic.dll || exit /b 1
)
cl /nologo /std:c17 /utf-8 /W4 /WX /wd4459 /wd4210 /O2 /MT /I. /Ibuild\%1 /I%2 /Fobuild\%1\ /Febuild\%1\%3.exe %4 %5 %6 runtime.c %2\Main.c %ICONRES% user32.lib gdi32.lib dwmapi.lib advapi32.lib uxtheme.lib comdlg32.lib shell32.lib comctl32.lib ole32.lib msimg32.lib windowscodecs.lib /link %DBGFLAGS% /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:visualc.manifest
exit /b %errorlevel%
:workspace
set "OUT=.exe"
set "MAKE="
set "LINK_AS=/SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:visualc.manifest"
if "%4"=="console" set "LINK_AS=/SUBSYSTEM:CONSOLE /MANIFEST:EMBED /MANIFESTINPUT:visualc.manifest"
if "%4"=="service" set "LINK_AS=/SUBSYSTEM:CONSOLE /MANIFEST:EMBED /MANIFESTINPUT:visualc.manifest"
if "%4"=="dll" set "OUT=.dll"
if "%4"=="dll" set "MAKE=/LD"
if "%4"=="dll" set "LINK_AS=/MANIFEST:NO /PDB:build\%1\App.pdb"
if "%4"=="library" goto library
rc /nologo /fo "build\%1\app.res" "build\%1\app.rc" || exit /b 1
cl /nologo /std:c17 /utf-8 /MT /MP4 /D_CRT_SECURE_NO_WARNINGS= /I. /Ibuild\%1 /Ibuild\%1\extra /Fobuild\%1\ /Febuild\%1\%3%OUT% %MAKE% @build\%1\units.rsp build\%1\app.res oleaut32.lib user32.lib gdi32.lib dwmapi.lib advapi32.lib ole32.lib comctl32.lib comdlg32.lib shell32.lib msimg32.lib windowscodecs.lib uxtheme.lib /link %5 %6 %LINK_AS%

exit /b %errorlevel%
:library
del /q build\%1\*.obj 2>nul
cl /nologo /c /std:c17 /utf-8 /MT /MP4 /D_CRT_SECURE_NO_WARNINGS= /I. /Ibuild\%1 /Ibuild\%1\extra /Fobuild\%1\ @build\%1\units.rsp || exit /b 1
lib /nologo /out:build\%1\App.lib build\%1\*.obj
exit /b %errorlevel%
:includes
>build\includes.txt echo %INCLUDE%
exit /b 0
:bundled
call .\compiler.cmd %*
exit /b %errorlevel%
