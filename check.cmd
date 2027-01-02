@echo off
setlocal
cd /d "%~dp0"
call .\bootstrap.cmd || exit /b 1
build\seed\VisualC.exe --next || exit /b 2
build\next\VisualC.exe --verify || exit /b 3
fc /b build\next\Main.ui.h build\verify\Main.ui.h || exit /b 4
fc /b build\next\designer.h build\verify\designer.h || exit /b 4
fc /b build\next\handlers.inc build\verify\handlers.inc || exit /b 4
fc /b build\next\designer.rc build\verify\designer.rc || exit /b 4
build\verify\VisualC.exe --counter || exit /b 5
build\verify\VisualC.exe --test || exit /b 6
build\test\Counter.exe || exit /b 7
if "%1"=="build" echo Bootstrap, self-build and counter tests passed.& exit /b 0
build\verify\VisualC.exe --check-ui || exit /b 8
build\verify\VisualC.exe --designer-test || exit /b 9
build\verify\VisualC.exe --advanced-test || exit /b 10
build\verify\VisualC.exe --semantic-test || exit /b 11
build\verify\VisualC.exe --integration-test || exit /b 12
build\verify\VisualC.exe --paint-test || exit /b 13
build\verify\VisualC.exe --workspace-test || exit /b 19
build\verify\VisualC.exe --code-test || exit /b 20
build\verify\VisualC.exe --visual-test || exit /b 14
build\verify\VisualC.exe --self-test || exit /b 15
build\verify\VisualC.exe --extension-test || exit /b 16
build\verify\VisualC.exe --project-test || exit /b 17
build\verify\VisualC.exe --feature-test || exit /b 18
echo Live problems, quick fixes, event lists, settings, built-in functions, properties, tabs, project files, recovery, application menus, pictures, events, build cache, custom panes, menus, toolbars, commands, self-host editor, dark controls, dialogs, flat icons, resizing, folding, search, project settings, semantic references, parameter hints, SQLite, ActiveX, hover, multi-form, debugger, self-build, counter, theme, DPI, docking and designer tests passed.

