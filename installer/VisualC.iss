#define Version GetStringFileInfo("..\build\seed\VisualC.exe", "ProductVersion")
[Setup]
AppId={{850C3A5B-8510-49CE-8552-7CD39B5CFAF6}
AppName=VisualC
AppVersion={#Version}
AppPublisher=Wimukthi Bandara
AppPublisherURL=https://github.com/Wimukthi/VisualC
AppUpdatesURL=https://github.com/Wimukthi/VisualC/releases
DefaultDirName={autopf}\VisualC
DefaultGroupName=VisualC
#ifdef Validate
PrivilegesRequired=lowest
Uninstallable=no
CreateUninstallRegKey=no
UsePreviousAppDir=no
#else
PrivilegesRequired=admin
#endif
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
DisableProgramGroupPage=yes
DisableWelcomePage=no
WizardStyle=modern
SetupIconFile=..\assets\VisualC.ico
UninstallDisplayIcon={app}\build\seed\VisualC.exe
OutputDir=output
#ifdef Validate
OutputBaseFilename=Validation
#else
OutputBaseFilename=VisualC-Setup-x64
#endif
VersionInfoVersion={#Version}.0
Compression=lzma2/fast
SolidCompression=yes
CloseApplications=yes
RestartApplications=no
ChangesEnvironment=no
ChangesAssociations=yes
[Tasks]
Name: desktopicon; Description: "Create a desktop shortcut for all users"; Flags: unchecked
[Files]
Source: "..\build\compiler\bin\clang.exe"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\clang-23.exe"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\ld.lld.exe"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\llvm-rc.exe"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\llvm-ar.exe"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\llvm-dlltool.exe"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\libLLVM-23.dll"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\libclang-cpp.dll"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\libc++.dll"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\libunwind.dll"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\mingw32-common.cfg"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\bin\x86_64-w64-windows-gnu.cfg"; DestDir: "{app}\build\compiler\bin"; Flags: ignoreversion
Source: "..\build\compiler\LICENSE.TXT"; DestDir: "{app}\build\compiler"; Flags: ignoreversion
Source: "..\build\compiler\include\*"; DestDir: "{app}\build\compiler\include"; Excludes: "c++\*,ddk\*"; Flags: ignoreversion recursesubdirs
Source: "..\build\compiler\lib\clang\23\include\*"; DestDir: "{app}\build\compiler\lib\clang\23\include"; Flags: ignoreversion recursesubdirs
Source: "..\build\compiler\lib\clang\23\lib\windows\libclang_rt.builtins-x86_64.a"; DestDir: "{app}\build\compiler\lib\clang\23\lib\windows"; Flags: ignoreversion
Source: "..\build\compiler\lib\clang\23\lib\windows\libclang_rt.asan_*-x86_64*"; DestDir: "{app}\build\compiler\lib\clang\23\lib\windows"; Flags: ignoreversion
Source: "..\build\compiler\x86_64-w64-mingw32\bin\libclang_rt.asan_dynamic-x86_64.dll"; DestDir: "{app}\build\compiler\x86_64-w64-mingw32\bin"; Flags: ignoreversion
Source: "..\build\compiler\x86_64-w64-mingw32\bin\libc++.dll"; DestDir: "{app}\build\compiler\x86_64-w64-mingw32\bin"; Flags: ignoreversion
Source: "..\build\compiler\x86_64-w64-mingw32\bin\libunwind.dll"; DestDir: "{app}\build\compiler\x86_64-w64-mingw32\bin"; Flags: ignoreversion
Source: "..\build\compiler\resource18\*"; DestDir: "{app}\build\compiler\resource18"; Flags: ignoreversion recursesubdirs
Source: "..\build\compiler\x86_64-w64-mingw32\share\mingw32\*"; DestDir: "{app}\build\compiler\x86_64-w64-mingw32\share\mingw32"; Flags: ignoreversion recursesubdirs
Source: "..\build\compiler\x86_64-w64-mingw32\lib\*"; DestDir: "{app}\build\compiler\x86_64-w64-mingw32\lib"; Excludes: "libc++*,libonecore*,libnano*,libwindowscoreheadless*"; Flags: ignoreversion
Source: "installed.marker"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\seed\VisualC.exe"; DestDir: "{app}\build\seed"; Flags: ignoreversion
Source: "..\build\seed\semantic.dll"; DestDir: "{app}\build\seed"; Flags: ignoreversion
Source: "..\*.c"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\*.h"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\*.inc"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\*.def"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\*.cmd"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\visualc.manifest"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\ide\*"; DestDir: "{app}\ide"; Flags: ignoreversion
Source: "..\native\*"; DestDir: "{app}\native"; Flags: ignoreversion recursesubdirs
Source: "..\assets\*"; DestDir: "{app}\assets"; Flags: ignoreversion
Source: "..\Lessons\*"; DestDir: "{app}\Lessons"; Flags: ignoreversion
Source: "..\Examples\*"; DestDir: "{app}\Examples"; Flags: ignoreversion; Excludes: "*.db,*.tmp"
Source: "..\Counter\*"; DestDir: "{app}\Counter"; Flags: ignoreversion
Source: "..\docs\*"; DestDir: "{app}\docs"; Flags: ignoreversion recursesubdirs
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE-EXCEPTION"; DestDir: "{app}"; Flags: ignoreversion
#ifndef Validate
[Icons]
Name: "{commonprograms}\VisualC"; Filename: "{app}\build\seed\VisualC.exe"; WorkingDir: "{app}"
Name: "{commondesktop}\VisualC"; Filename: "{app}\build\seed\VisualC.exe"; WorkingDir: "{app}"; Tasks: desktopicon
[Registry]
; Projects open with a double-click. Uninstalling removes these entries.
Root: HKLM; Subkey: "Software\Classes\.visualc"; ValueType: string; ValueData: "VisualC.Project"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\VisualC.Project"; ValueType: string; ValueData: "VisualC project"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\VisualC.Project\DefaultIcon"; ValueType: string; ValueData: "{app}\assets\Project.ico"
Root: HKLM; Subkey: "Software\Classes\VisualC.Project\shell\open"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "VisualC"
Root: HKLM; Subkey: "Software\Classes\VisualC.Project\shell\open\command"; ValueType: string; ValueData: """{app}\build\seed\VisualC.exe"" ""%1"""
[Run]
Filename: "{app}\build\seed\VisualC.exe"; Description: "Start VisualC"; Flags: postinstall nowait skipifsilent runasoriginaluser
#endif

