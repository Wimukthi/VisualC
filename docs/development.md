# Build VisualC with VisualC

[Guide](README.md) · [Reference](reference.md) · [Release files](https://github.com/Wimukthi/VisualC/releases)

![VisualC editing its own Main.c](images/self.png)

## Start inside the installed IDE

1. Choose **File → Open VisualC Source** or press **Ctrl+Shift+V**. Save changes to the current project when prompted.
2. Select a file in Project Explorer. The tree lists the designer forms, C translation units, included modules, resource scripts and compiler commands. Ctrl+Page Up and Ctrl+Page Down cycle through the list.
3. Click **Designer forms ▾** in Project Explorer. Choose **Main.form** for the shell, **Settings.form** for the settings dialog, or **HelpMenu.form** for Help commands.
4. In **HelpMenu.form**, select **About VisualC**. Change **Text** to **About my build**, press Enter and save with Ctrl+S. Double-click the row to inspect its C handler. Press F7 to return to the design.
5. Press F5. The running IDE generates its own header, compiles the source, links another copy and launches it in self-host mode. Verify your change in the new window. You can repeat the process there. **Run → Rebuild VisualC** compiles without launching.
6. Close the child before rebuilding from its parent. The parent executable stays intact. A failed build reports errors in Output. Use File → New Project or File → Open Project to return to app development.

The code editor supports highlighting, local suggestions, search and folding in this mode. Form-specific libclang requests and application debugging are disabled while editing VisualC itself. Run F5 for full compiler diagnostics. The project edits one file at a time and prompts on a switch. The [designer walkthrough](designing-visualc.md) explains which fields control the shell and how to extend it.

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
| `build/work<process-id>` | Snapshot, objects and output of your own project. Removed on exit, or at the next start after a crash. |
| [ide/project_test.inc](../ide/project_test.inc) | Tests for saving, recovery, menus, pictures, events, the build cache and crash reports |
| [theme.inc](../theme.inc) | Native control rendering and theme handling |

## Quality checks

Run `check.cmd` before packaging. `check.cmd build` stops after the self-build and counter tests, which need no visible desktop. CI runs that part with MSVC. It creates successive IDE generations and compares generated headers. It tests the designer, source navigation, compiler service, native control behavior, SQLite, ActiveX, breakpoints, stepping, theme changes, DPI transitions and repaint bounds. The ActiveX test requires a registered Shell.Explorer.2 component. The debugger test uses Windows DbgEng.

The self-host editor test reads each listed file, round-trips every IDE form, checks a menu-to-C navigation jump, builds a child and runs its UI checks. The designer test compiles a 160-control application and reloads 15 forms with a 1,400-control startup form. The extension fixture exercises 105 numbered designs, a sparse command number of 100000 and a click on the 140th additional control in the built-in Properties pane. It also binds the sparse command to Help, the standard toolbar and About, rebuilds the IDE and clicks the dialog button. The extension test creates a command, pane, toolbar and menu in a fresh build directory. It checks binding after a rename, automatic C handler registration, button activation, toolbar hit testing, overflow on small screens and dock restoration in the rebuilt IDE. The installation smoke test uses a separate non-elevating build of the same file list and runs inside a temporary staging folder.

## Keep the guide current

- After changing commands, controls, dialog fields or runtime declarations, run `node tools/reference.mjs`. Commit [the generated reference](reference.md) with the code. CI runs `node tools/reference.mjs --check` on pushes and pull requests to catch stale reference content and broken local guide links.
- For UI changes set `VISUALC_DOCS=1` in a Windows terminal, run `check.cmd`, then run `node tools/screenshots.mjs` with Node 22 or newer. Inspect the six window captures and four self-host screenshots before committing. Keep the test windows unobstructed.
- Update the matching tutorial and release notes when behavior changes. The generator cannot determine whether narrative guidance or screenshots are still accurate.

## Package a release

Update both version macros in [version.h](../version.h). Build and test first. Run `installer\package.cmd` with Inno Setup 6 installed. It creates `VisualC-Setup-x64.exe` and `VisualC.update` in `installer/output`. Publish every file from that folder together under the matching release tag, for example `v0.1.0`. Verify the published file digest and startup feed after publication.

### Sign updates

Without a signing key, the update check relies on HTTPS and the SHA-256 published with the release. Anyone who can change the release can change both. A signing key closes that gap.

1. Run `installer\keygen.cmd` once. It stores a private key in your Windows account and writes the public half to [ide/update_key.h](../ide/update_key.h).
2. Run `installer\digest.cmd backup E:\visualc-key.bin` and keep that file offline. If you lose the key, installed copies refuse every later update. Use `restore` to bring it to another computer.
3. Commit `ide/update_key.h`, rebuild and package. Packaging then also writes `VisualC.signed`. Publish it with every later release.

Keep publishing `VisualC.update`, because copies built without a key still read it.

### Sign the programs

Windows shows an unknown publisher until the files carry a code signing certificate. Install the certificate and set `VISUALC_SIGN_THUMBPRINT` to its thumbprint before running `installer\package.cmd`. The script signs `VisualC.exe` and the setup program with `signtool`.
