# Build VisualC with VisualC

[Guide](README.md) · [Reference](reference.md) · [Release files](https://github.com/Wimukthi/VisualC/releases)

![VisualC editing its own Main.c](images/self.png)

## Start inside the installed IDE

1. Choose **File → Open VisualC Source** or press **Ctrl+Shift+V**. Save changes to the current project when prompted.
2. Select a file in Project Explorer. The tree lists the form, C translation units, included modules, resource scripts and compiler commands. Ctrl+Page Up and Ctrl+Page Down cycle through the list.
3. Open **Main.form** to inspect the base window. Preserve the `source` Edit and `status` Label. The menu, docking, toolbars, editor, property controls and designer canvas are implemented in C. Use `ide/shell.inc`, `ide/dock.inc` and `ide/workspace.inc` for those changes.
4. Try a small change in `ide/shell.inc`, such as changing the About menu caption. Press Ctrl+S. The editor checks for external changes before replacing a source file.
5. Press F5. The running IDE generates its own header, compiles the source, links another copy and launches it in self-host mode. Verify your change in the new window. You can repeat the process there. **Run → Rebuild VisualC** compiles without launching.
6. Close the child before rebuilding from its parent. The parent executable stays intact. A failed build reports errors in Output. Use File → New Project or File → Open Project to return to app development.

The code editor supports highlighting, local suggestions, search and folding in this mode. Form-specific libclang requests and application debugging are disabled while editing VisualC itself. Run F5 for full compiler diagnostics. The project edits one file at a time and prompts on a switch. It does not regenerate the C shell from the designer.

## Reproduce from a checkout

Use a Windows x64 command prompt at the repository root.

```bat
tools\get-compiler.cmd
bootstrap.cmd
check.cmd
build\seed\VisualC.exe --self
```

The first command downloads and checks the pinned [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases) UCRT archives. The package uses 20261215 compiler tools and the 20240619 Clang 18 resource headers for libclang 18.1.1. Compiler code generation and semantic analysis have separate header requirements. Only the selected x64 distribution files go into the installer. LLVM and mingw-w64 notices ship alongside the toolchain. See [semantic library provenance](../native/README.md).

If the bundled compiler is absent, the build scripts also support MSVC with an x64 developer prompt or discovery through vswhere. A tiny [bootstrap](../bootstrap.c) builds the first copy. The running VisualC executable then invokes its own form generator and native compiler driver. The C compiler and linker themselves are upstream tools.

| Path | Purpose |
| --- | --- |
| `build/seed` | First executable and semantic service |
| `build/next`, `build/verify` | Successive self-build generations made by the test suite |
| `build/host<process-id>` | Interactive self-build and its build log |
| [ide/self.inc](../ide/self.inc) | Source list, conflict checks and child launch |
| [build.c](../build.c) | Form parsing, header generation and build orchestration |
| [theme.inc](../theme.inc) | Native control rendering and theme handling |

## Quality checks

Run `check.cmd` before packaging. It creates successive IDE generations and compares generated headers. It tests the designer, source navigation, compiler service, native control behavior, SQLite, ActiveX, breakpoints, stepping, theme changes, DPI transitions and repaint bounds. The ActiveX test requires a registered Shell.Explorer.2 component. The debugger test uses Windows DbgEng.

The self-host editor test reads each listed file, opens the actual IDE form, builds a child and runs its UI checks. The installation smoke test uses a separate non-elevating build of the same file list and runs inside a temporary staging folder.

## Keep the guide current

- After changing commands, controls, dialog fields or runtime declarations, run `node tools/reference.mjs`. Commit [the generated reference](reference.md) with the code. CI runs `node tools/reference.mjs --check` on pushes and pull requests to catch stale reference content and broken local guide links.
- For UI changes set `VISUALC_DOCS=1` in a Windows terminal, run `check.cmd`, then run `node tools/screenshots.mjs` with Node 22 or newer. Inspect all six window captures and the self-host screenshot before committing. Keep the test windows unobstructed.
- Update the matching tutorial and release notes when behavior changes. The generator cannot determine whether narrative guidance or screenshots are still accurate.

## Package a release

Update both version macros in [version.h](../version.h). Build and test first. Run `installer\package.cmd` with Inno Setup 6 installed. It creates `VisualC-Setup-x64.exe` and `VisualC.update` in `installer/output`. Publish both files together under the matching release tag, for example `v0.1.0`. Verify the published file digest and startup feed after publication.
