@echo off
set "VCROOT="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
for /f "usebackq delims=" %%D in (`"%VSWHERE%" -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCROOT=%%D"
if not defined VCROOT goto missing
call "%VCROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul || goto missing
where rc.exe >nul 2>nul || goto missing
exit /b 0
:missing
echo Install Microsoft C++ Build Tools for x64 and a Windows SDK using Visual Studio Installer. 1>&2
exit /b 1
