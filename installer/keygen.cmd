@echo off
rem Create the key that signs updates. Run this once, then back the key up:
rem   installer\digest.cmd backup E:\visualc-key.bin
call "%~dp0digest.cmd" keygen
exit /b %errorlevel%
