@echo off
setlocal
cd /d "%~dp0.."
if not exist build\seed\VisualC.exe call .\bootstrap.cmd || exit /b 1
set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=ISCC.exe"
rem Set VISUALC_SIGN_THUMBPRINT to an installed code signing certificate to
rem sign the IDE and the setup program.
call :sign build\seed\VisualC.exe || exit /b 1
"%ISCC%" /Qp installer\VisualC.iss || exit /b 1
call :sign installer\output\VisualC-Setup-x64.exe || exit /b 1
call installer\digest.cmd || exit /b 1
type installer\output\VisualC.update
exit /b 0
:sign
if not defined VISUALC_SIGN_THUMBPRINT exit /b 0
where signtool.exe >nul 2>nul
if errorlevel 1 call .\toolchain.cmd || exit /b 1
signtool.exe sign /sha1 %VISUALC_SIGN_THUMBPRINT% /fd sha256 /tr http://timestamp.digicert.com /td sha256 "%~1"
exit /b %errorlevel%
