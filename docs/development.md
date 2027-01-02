[Documentation](README.md) › **Build from source**

# Build VisualC with VisualC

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

## How the newer parts work

| Part | How it works |
| --- | --- |
| [ide/text.inc](../ide/text.inc), [ide/code.inc](../ide/code.inc) | The code editor. The first file stores the text in one block with a movable gap, a table of lines, folds and undo. The second draws the visible lines and handles the keys and the mouse. |
| [ide/layout.inc](../ide/layout.inc), [ide/bars.inc](../ide/bars.inc), [ide/areas.inc](../ide/areas.inc) | Docked panels, the customizable toolbars and the menus of a right click |
| [ide/pictures.inc](../ide/pictures.inc) | Loads pictures for the designer and makes icons in all sizes |
| [ide/projectfile.inc](../ide/projectfile.inc) | Reads and writes the `.visualc` [project file](projects.md#the-project-file). [files.inc](../ide/files.inc) saves all files of a project together or none. |
| [ide/safety.inc](../ide/safety.inc) | Runs the static analyzer of the bundled clang on a copy of the code when it has no errors. [native/safety.h](../native/safety.h) is included only there. It makes the analyzer consider a failing `malloc` and compares text lengths with arrays. |
| [ide/checked.inc](../ide/checked.inc) | F5 builds with AddressSanitizer and turns its report into plain words. Exported programs never contain it. |
| [ide/lessons.inc](../ide/lessons.inc) | The Learn C window. [Lessons/lessons.txt](../Lessons/lessons.txt) holds the words, the checks and the solutions. The feature test solves every step and runs every program. |
| [widgets.c](../widgets.c) | The controls VisualC draws itself. Added to a program only when a form uses one. |
| [smooth.inc](../smooth.inc), [draw.inc](../draw.inc) | Shapes with smooth edges, and the drawing functions for a PictureBox |
| [winservice.c](../winservice.c) | Everything around `Service_Run` |

## License notices

VisualC is under the [GPL, version 3](../LICENSE). Files that become part of finished programs also carry the [VisualC Runtime Exception](../LICENSE-EXCEPTION), so those programs can have any license. Put the same first line into a new file that is compiled into programs, and add it to the list in the exception.

## Quality checks

Run `check.cmd` before packaging. `check.cmd build` stops after the self-build and counter tests, which need no visible desktop. CI runs that part with MSVC. It creates successive IDE generations and compares generated headers. It tests the designer, source navigation, compiler service, native control behavior, SQLite, ActiveX, breakpoints, stepping, theme changes, DPI transitions and repaint bounds. The ActiveX test requires a registered Shell.Explorer.2 component. The debugger test uses Windows DbgEng. The feature test covers the built-in functions, project types, memory checks, lessons, newer controls, properties, tabs, event lists, live problems, settings and search. Its windows appear on the screen and change colors for a moment, so leave the keyboard alone while it runs.

The self-host editor test reads each listed file, round-trips every IDE form, checks a menu-to-C navigation jump, builds a child and runs its UI checks. The designer test compiles a 160-control application and reloads 15 forms with a 1,400-control startup form. The extension fixture exercises 105 numbered designs, a sparse command number of 100000 and a click on the 140th additional control in the built-in Properties pane. It also binds the sparse command to Help, the standard toolbar and About, rebuilds the IDE and clicks the dialog button. The extension test creates a command, pane, toolbar and menu in a fresh build directory. It checks binding after a rename, automatic C handler registration, button activation, toolbar hit testing, overflow on small screens and dock restoration in the rebuilt IDE. The installation smoke test uses a separate non-elevating build of the same file list and runs inside a temporary staging folder.

## Keep the documentation current

The reference pages, the settings page and the offline help are generated from the lines the program itself shows:

| File | Contents |
| --- | --- |
| [functions.def](../functions.def) | Every built-in function |
| [properties.def](../properties.def) | Every control and property |
| [options.def](../ide/options.def) | Every setting |
| [errors.def](../ide/errors.def) | Plain words for compiler messages |
| [safety.def](../ide/safety.def) | Plain words for mistakes with memory |
| [commands.def](../ide/commands.def) | Every command and its tip |

Run `node tools/reference.mjs` after changing them, and `node tools/reference.mjs --check` to find stale pages and broken links. For new pictures run `check.cmd` with `VISUALC_DOCS=1` and then `node tools/screenshots.mjs`. Node is only needed for this.

Look at the new pictures before committing them, and keep the test windows uncovered while they are taken. CI checks the generated pages and all links. It cannot tell whether a hand-written page still describes the program, so update those yourself.

## Package a release

Update both version macros in [version.h](../version.h). Build and test first. Run `installer\package.cmd` with Inno Setup 6 installed. It creates `VisualC-Setup-x64.exe` and `VisualC.update` in `installer/output`. Publish every file from that folder together under the matching release tag, for example `v0.4.0`. Verify the published file digest and startup feed after publication.

### Sign updates

Without a signing key, the update check relies on HTTPS and the SHA-256 published with the release. Anyone who can change the release can change both. A signing key closes that gap.

1. Run `installer\keygen.cmd` once. It stores a private key in your Windows account and writes the public half to [ide/update_key.h](../ide/update_key.h).
2. Run `installer\digest.cmd backup E:\visualc-key.bin` and keep that file offline. If you lose the key, installed copies refuse every later update. Use `restore` to bring it to another computer.
3. Commit `ide/update_key.h`, rebuild and package. Packaging then also writes `VisualC.signed`. Publish it with every later release.

Keep publishing `VisualC.update`, because copies built without a key still read it.

### Sign the programs

Windows shows an unknown publisher until the files carry a code signing certificate. Install the certificate and set `VISUALC_SIGN_THUMBPRINT` to its thumbprint before running `installer\package.cmd`. The script signs `VisualC.exe` and the setup program with `signtool`.

## Performance

Release applications default to speed optimization. The bundled compiler builds sources in parallel and reuses the objects of unchanged ones. The MSVC backend can use up to four concurrent compilation workers. Repeated launches within the same session can reuse a successful build when the source snapshots, runtime inputs, target executable and debug mode match. Projects with additional preprocessor directives bypass reuse. Code painting is debounced and applied around visible lines. The designer reuses a drawing buffer. Undo snapshots copy the populated controls. Inactive application forms store only their actual C and state text. Designer files are discovered during compilation and when opening the source project. The running IDE uses compiled tables, cached child handles and indexed command dispatch. The debugger library loads on demand. The compiler service runs on a background thread and coalesces pending requests. Its native DLLs load on demand and unload after 45 seconds idle. Generated applications do not ship libclang. SQLite and ActiveX support are included only when used. Hover updates use clipped, buffered painting. The designer reuses its canvas bitmap and limits control-move invalidation to the old and new bounds and the position readout.
