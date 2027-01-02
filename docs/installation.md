[Documentation](README.md) › **Install VisualC**

# Install VisualC

## Windows x64

1. Download [VisualC-Setup-x64.exe](https://github.com/Wimukthi/VisualC/releases/latest/download/VisualC-Setup-x64.exe) from the official release.
2. Verify the download before running it. For example, run `certutil -hashfile VisualC-Setup-x64.exe SHA256` and compare the result with the 64-character digest in the release's `VisualC.update` file. The release is unsigned. Windows may show an unknown publisher warning.
3. Run the installer and approve installation for all users. The default folder is `C:\Program Files\VisualC`. A Start menu entry is included. The desktop shortcut is optional. Project files, which end in `.visualc`, get their own icon and open with a double-click.
4. Launch VisualC normally. Press F5 on the sample project. You can compile apps and rebuild the IDE using the included x64 LLVM-MinGW tools without installing Visual Studio.

The installer targets Windows 10 version 1809 or later on x64. The IDE, its compiler, headers, linker and code analysis library use native Windows binaries. No .NET runtime, Node, Python or separate Windows SDK is required to run this distribution.

## Windows versions

| Windows | VisualC and the programs you make |
| --- | --- |
| Windows 11 | Supported and tested |
| Windows 10, version 1809 or later, 64-bit | Supported |
| Windows 10 before version 1809 | Not supported |
| Windows 8.1, 8, 7 and older | Not supported |
| 32-bit Windows | Not supported |

Press Windows+R and enter `winver` to see your version.

## Where files live

| Location | Contents |
| --- | --- |
| Program Files under VisualC | Installed IDE, read-only source template, compiler and libraries |
| `%LOCALAPPDATA%\VisualC\0.4.0` | Your editable IDE source, examples and build working directory for this release |
| `build\work<process-id>` under that directory | App snapshots, compiler output, generated C and debug symbols |
| Your chosen save directory | Your own form project, handlers and state headers |

Keep projects in your documents or a source repository. Save meaningful edits to the IDE itself in version control. A new version starts with its own source tree. Uninstalling removes installed files, shortcuts and the link to project files. Per-user sources and project data remain.

## Updates

![About dialog and update controls](images/about.png)

VisualC checks GitHub Releases a few seconds after launch when enabled. **Help → Check for Updates** checks manually. Disable startup checks in Tools → Settings or Help → About VisualC.

The client reads a version and SHA-256 from a fixed HTTPS feed. For a newer version it asks before downloading the release installer. Copies built with a [release key](development.md#sign-updates) also require a valid signature on both. It compares the downloaded file against the digest, asks again before starting setup and lets Windows request elevation. Keep the current IDE open if you need to save work first. Close builds, debug sessions and child applications before updating.

The digest protects against an incomplete or mismatched download. Both files come from the same GitHub release. This check does not authenticate the publisher independently of GitHub.

## Troubleshooting

- **No compiler found** — Reinstall the complete package if files have been moved. For a source checkout, follow the [bootstrap steps](development.md).
- **Build error** — Open Output with Ctrl+L. Verify the failing filename, method and line, then correct the first error and rebuild.
- **An ActiveX component cannot start** — Check the installed 64-bit registration and vendor license. A 32-bit OCX cannot load in the x64 app.
- **A database is missing** — A relative SQLite path resolves from the working directory. Use an explicit writable path if you need to share data across builds.
- **A window looks different** — Check the project theme independently of the IDE theme. System dialogs and third-party controls can use their own colors.
