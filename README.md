<p align="center"><img src="assets/VisualC.png" alt="VisualC" width="128"></p>

<h1 align="center">VisualC</h1>

<p align="center"><strong>Draw a form. Double-click a control. Write C.</strong></p>
<p align="center">
  <a href="https://github.com/Wimukthi/VisualC/releases/latest/download/VisualC-Setup-x64.exe">Download for Windows x64</a> ·
  <a href="docs/README.md">User guide</a> ·
  <a href="docs/reference.md">C API and shortcuts</a> ·
  <a href="docs/development.md">Build from source</a>
</p>

![The VisualC designer with a selected button, the toolbox and docked tool windows](docs/images/designer.png)

VisualC pairs a VB6-style form designer with native C17. Create a Windows application, write event handlers, inspect a breakpoint and export an executable from one workspace. The IDE and generated applications use Win32 and require no .NET runtime.

> **Self-contained Windows x64 installer**  Includes the native C compiler, linker, resource compiler and headers. No separate Visual Studio installation is needed. Setup defaults to Program Files for all users and asks for administrator approval. The first release is unsigned. See [installation and upgrades](docs/installation.md).

### Change the IDE itself

Choose **File → Open VisualC Source** and press **F5** to build and launch a second VisualC. Open **Designer forms ▾** in Project Explorer to [edit the IDE itself](docs/designing-visualc.md), or add dockable windows, menus, toolbars and commands without manual registration. [Follow the self-hosting walkthrough](docs/development.md).


| Design | Code | Ship |
| --- | --- | --- |
| [Build your first form](docs/README.md) | [Debug a native app](docs/debugging.md) | [Set the output version](docs/settings.md) |
| [Explore the toolbox](docs/reference.md) | [Try multiple forms](Examples/Clock.form) | [Build VisualC with itself](docs/development.md) |

## Try it

The startup project is an unsaved click counter. Press **F5** to run it, then **Shift+F5** to request that it close. Double-click Add one to visit its handler. Press F7 to return to the designer.

To build a new example, choose **File → New Project**, drag a Label and Button onto the form, then double-click the button. Type the following inside the new function and press F5.

~~~c
ui_text(form->label1, L"Hello from C!");
~~~

**File → Save Project** writes three sibling files per form. For a project called Hello they are Hello.form, Hello.c and Hello.state.h. Keep them together and reopen Hello.form. Form 2 adds Hello.Form2.form, Hello.Form2.c and Hello.Form2.state.h. Always open the first .form file. F5 builds a snapshot that includes unsaved edits. **File → Make Application.exe** compiles a standalone executable and prompts for the destination.

## Editor and project shortcuts

| Action | Shortcut |
| --- | --- |
| Project Properties | Alt+Enter |
| Complete symbol, parameter info, type | Ctrl+Space, Ctrl+Shift+Space, Ctrl+K |
| Go to definition, find references in this form | F12, Shift+F12 |
| Find text in the active document | Ctrl+F, then Enter or Shift+Enter |
| Replace, go to line | Ctrl+H, Ctrl+G |
| Indent or outdent the selected lines | Tab, Shift+Tab |
| Next or previous match | F3 or Shift+F3 |
| Toggle the innermost block | Ctrl+Shift+M or click the gutter box |
| Fold top-level blocks, expand all | Ctrl+Shift+F, Ctrl+Shift+U |

**Project → Project Properties** sets the startup form, default export name, optimization for ordinary runs and exports, and whether warnings fail a build. Save with Ctrl+S. Debug sessions use /Od and symbols. Add C and header files, an application menu, pictures and form events as described in [Projects](docs/projects.md). Existing projects retain their startup form and default to /O2 and strict warnings.

The editor context menu includes semantic navigation and outlining. Double-click a reference in Output to jump to it. Parameter Info marks the current argument in brackets. Editing or changing documents expands folded code. See the [workflow comparison and test coverage](Visual-Studio-review.md).

The blue and mint toolbar and toolbox artwork is drawn by native C in `ide/icons.inc`. The application icon is embedded from `assets/VisualC.ico`. Run `assets\makeicon.cmd` after updating the source PNG.

## Multiple forms

Open [Examples/Clock.form](Examples/Clock.form) with File → Open Project. F5 runs a timer. Open details creates a second window whose scrollbar updates a label. The two forms have separate controls, handlers and state.

Use **Project → Add Form** or Ctrl+M. Click the project title to select a form, or use Ctrl+Page Up and Ctrl+Page Down. **Project → Set as Startup Form** selects the window that owns the message loop. A star marks it in Project Explorer. Each form gets a stable number and one window instance. Call `ui_show(2);` to create or restore Form 2 and `ui_close(2);` to hide it. Closing the startup form exits the app. State survives while a secondary window is hidden. Separate forms can use the same event names. Give other non-static C functions unique external names.

## Code and debugging

The native Rich Edit editor colors C tokens, comments, literals and calls. Type `form->` or `form->state.` for control and field suggestions. Ctrl+Space opens the list manually. Use arrows and Enter or Tab to accept. Typing an opening parenthesis after a runtime helper shows the signature in the status bar. Immediate local suggestions are followed by compiler-ranked results from a native libclang service. The compiler sees unsaved C and state declarations, the generated form header and the active build's MSVC and Windows SDK include paths. Use Ctrl+K for the type at the caret, F12 for a declaration or definition, and Ctrl+Shift+D for diagnostics. The editor marks the first matching diagnostic in the gutter after an idle pause. External headers are parsed and their locations reported. The editor opens project source and state files only. Analysis covers the active translation unit, without a persistent whole-workspace reference index. The selected native build compiler is authoritative for diagnostics.

1. In Clock.form, open the timer handler and click the line-number gutter on the call to ui_set_number, or press F9. Set breakpoints on executable lines before debugging.
2. Press F5 with a breakpoint set or use Debug → Debug / Continue (Ctrl+F5). The debug build uses PDB symbols and disables optimization. This IDE debugs its own build with the Windows debugging engine.
3. A crash stops at the failing line and names the exception. At a stop, Output displays the call stack and the first 12 available local variables or arguments. F10 steps over, F11 steps into, F5 continues and Shift+F5 ends the session. Debug → Pause interrupts a running program. Stops in Windows code may have no project source location.
4. Breakpoints use source line numbers and last until the project changes. A breakpoint on a line without code moves to the next line that has some. Recheck their positions after inserting or deleting lines. Edits made during debugging take effect on the next build. Regular runs without breakpoints and EXE exports use the optimization level in Project Properties.

## The workspace

- **View** toggles the Standard and Layout icon toolbars, Output and the four tool windows. Hover over a toolbar command to see its name in the status bar. Use Alt+F for File or Alt+V for View.
- **Toolbox** has 22 entries. Use the arrows above the controls or scroll to reach the full list. Drag a control to place it, or double-click a toolbox entry. Use the Document Outline below the tools to select overlapping controls.
- **Project Explorer** switches between the design, C handlers and per-form state. Click the arrow to collapse the tree or the project name to select another form.
- **Properties** edits names, captions, geometry and anchors. Press Enter to commit or Escape to revert. Select the form background to edit its title and size. Use lowercase C identifiers. Update any handwritten references when renaming a control. Use a vertical bar between list choices.
- **Form Layout** sets the initial runtime position. Drag the miniature form within the monitor. Its position is stored as percentages of the remaining desktop space.
- **Docking** uses fixed home positions. Drag the title strip to float a panel, then drag it back to its home edge. The toolbox belongs on the left and the other three panels belong on the right. Double-click the title strip to toggle docking. Close a panel with × and restore it from View. Window → Reset Window Layout restores the default workspace. Normal exit saves positions, visibility, toolbar and grid settings under build/workspace.ini.
- **Format** aligns, spaces and sizes [several selected controls](docs/projects.md#arrange-several-controls), centers them, changes stacking order, switches snapping and adjusts zoom. Large forms automatically fit the available space. Four corner handles resize controls. The bottom-right handle resizes the selected form.
- **Tools → Cycle Theme** switches between system, light and dark. The runtime uses Per-Monitor V2 scaling. Standard dialogs and system chrome follow Windows settings.

| Shortcut | Action |
|---|---|
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | New, open, save, save as |
| F4, Ctrl+R, Ctrl+T, Ctrl+L | Properties, Project Explorer, Toolbox, Output |
| F7, Shift+F7 | Toggle design and code, return to design |
| Ctrl+Z, Ctrl+Y | Undo or redo design edits |
| Ctrl+X, Ctrl+C, Ctrl+V, Ctrl+D | Cut, copy, paste, duplicate |
| Arrows, Ctrl+Arrows, Shift+Arrows | Move one unit, move eight units, resize |
| Alt while dragging | Bypass grid snapping |
| Ctrl+A, Ctrl+Click | Select every control, add one to the selection |
| Ctrl+Enter | More properties |
| Delete, Enter | Remove the selected controls, open the default event |
| F5, Shift+F5 | Start, stop the program or cancel the build |

## Writing handlers

Each control has one default event. Text input and list selection use Change. Buttons, labels, checkboxes and radio controls use Click. Double-clicking a bound control returns to its C definition. Deleting a control preserves its function. The generated form exposes named controls and a MainState value under form->state. Edit state.h to add variables.

The [reference](docs/reference.md#runtime-interface) lists the `ui_` functions. Text APIs use wide strings. List indices are zero-based. Anchor x stretches width, y stretches height, r follows the right edge, b follows the bottom edge and - keeps fixed bounds. Combine one horizontal and one vertical letter, such as xy or rb.

## Additional controls

| Control | Behavior |
|---|---|
| Frame | Visual group box. Controls remain children of the form. |
| PictureBox and Image | Set a PNG, JPG or BMP path, or call ui_picture. PictureBox adds a border. The build embeds the picture named in the designer. |
| HScrollBar and VScrollBar | Range 0–100. Read with ui_value and set with ui_position. |
| Timer | Interval in milliseconds, minimum 10. Double-click for Tick. Hidden forms skip ticks. |
| DriveListBox, DirListBox and FileListBox | List drives, subfolders or matching files. Set a folder or file pattern. Refresh a directory or file list using ui_directory(control, path, directories). |
| Shape and Line | Ellipse, rectangle and diagonal line drawing. |
| Data | Use a SQLite table or cycle through pipe-separated in-memory records. ui_index applies to the in-memory mode. |
| OLE | Native Windows Rich Edit surface for rich clipboard content. This is separate from ActiveX hosting. |
| ActiveX | Set a registered x64 ProgID or CLSID. The designer shows a placeholder, and the generated application hosts the control. |

## SQLite data binding

Open [Examples/Contacts.form](Examples/Contacts.form) and press F5. Enter a name and city, click Save and reopen the app to verify persistence. The example creates Contacts.db beside the project. Click the data bar for the next record. Use Previous to move back, New to start an insert, and Reload to discard edits.

1. Add a Data control and name it people. Set **Source** to `sqlite:Contacts.db|contacts` for an existing database or `sqlite:+Contacts.db|contacts` to permit creation. A relative path starts in the folder the program runs in. Use an absolute path for predictable deployment. The plus variant creates a missing table with an integer id and fields inferred from the bound controls. Existing tables are never migrated.
2. Select a TextBox, Multiline, CheckBox or Label and set **Binding** to `people.name` or another column. Labels display values read-only. Checkboxes use 0 and 1. Each data source supports 32 bound fields, simple SQL identifiers and SQLite rowid tables. Do not bind a writable control to a primary key. Rename bindings manually if the data source is renamed.
3. In button handlers call `ui_db_new(form->people)`, `ui_db_save(form->people)` or `ui_db_delete(form->people)`. Delete removes the current row immediately. Ask for confirmation in the application if needed. The return value is nonzero on success. Show `ui_db_error(form->people)` on failure.
4. Use `ui_db_move(form->people, direction)` with 1 for next, -1 for previous, 2 for first, -2 for last or 0 for reload. Navigation wraps. Edits block navigation until saved or discarded. Writes use parameterized statements and short transactions. If another connection changes the database, reload before updating or deleting.

## ActiveX

Choose Insert → ActiveX. Set ProgID to a locally registered, trusted 64-bit control or its brace-enclosed CLSID. Run to instantiate the control. A missing component displays an error on the form. Deployment requires the control, registration and any applicable vendor license on the target PC.

- `ui_ax_set(control, L"Property", L"value")` and `ui_ax_get(control, L"Property", buffer, capacity)` use Automation string conversion.
- `ui_ax_call(control, L"Method", NULL)` invokes a method with no arguments. Pass a string for one argument. `ui_ax_dispatch(control)` returns a borrowed IDispatch pointer for advanced C clients. Do not release that borrowed reference.
- Double-click the control to create its event handler. `ui_ax_event(control)` returns the latest DISPID for controls exposing a default dispatch event interface through IProvideClassInfo2. Events are asynchronous and do not forward arguments or cancellation. Windowless controls, custom licensing protocols, persistent ActiveX state and 32-bit OCXs are outside the tested configuration.

## Performance

Release applications default to speed optimization. The bundled compiler builds sources in parallel and reuses the objects of unchanged ones. The MSVC backend can use up to four concurrent compilation workers. Repeated launches within the same session can reuse a successful build when the source snapshots, runtime inputs, target executable and debug mode match. Projects with additional preprocessor directives bypass reuse. Code painting is debounced and applied around visible lines. The designer reuses a drawing buffer. Undo snapshots copy the populated controls. Inactive application forms store only their actual C and state text. Designer files are discovered during compilation and when opening the source project. The running IDE uses compiled tables, cached child handles and indexed command dispatch. The debugger library loads on demand. The compiler service runs on a background thread and coalesces pending requests. Its native DLLs load on demand and unload after 45 seconds idle. Generated applications do not ship libclang. SQLite and ActiveX support are included only when used. Hover updates use clipped, buffered painting. The designer reuses its canvas bitmap and limits control-move invalidation to the old and new bounds and the position readout.

## Building and testing

For a self-contained checkout run **tools\get-compiler.cmd**, then **bootstrap.cmd**. A checkout without LLVM-MinGW can use the x64 MSVC C compiler and Windows SDK. The fallback in toolchain.cmd uses vswhere and vcvars64 to discover the installed toolset. An x64 developer command prompt also works. **Run → Rebuild VisualC** builds another copy of the IDE from the checkout. The seed builds next and next builds verify. Close the intended output copy before replacing it.

**check.cmd** builds the three generations, compares the generated headers, exercises counter events and tests simulated DPI transitions and theme changes. The designer integration test floats and redocks panels, uses Project Explorer, moves the miniature form, simulates a toolbox drop, moves and resizes the control, edits a property, inserts a handler, saves and parses the form, compiles the app and confirms that a button click updates a label.

The advanced test checks control and state completion, C coloring, two-form save/reload, breakpoints, stepping, local variables, continuation, and the actual Clock example. The designer test records build and repeat-launch duration in its build/work directory.

The semantic test checks struct completion, invalid field diagnostics, definition lookup and Windows SDK header parsing. The integration test uses a disposable SQLite file and the registered Shell.Explorer.2 control without navigating to a website. The paint test sends 120 hover transitions and checks the repaint bounds. ActiveX tests need the registered test component.

The shell lives in [ide](ide), the form compiler in [build.c](build.c), and the application runtime in [runtime.c](runtime.c). [Earlier design notes](DESIGN-NOTES.md) describe the broader product direction.

## Limits

Projects, designer surfaces and control lists grow on demand. Available memory and Windows resources constrain practical project sizes. Each form has one C source and one state header, plus any shared source files. The preview approximates native controls. Only run trusted project code. The debugger requires a Windows installation that provides DbgEng and compatible symbol support. Test mixed-DPI monitor moves on the target hardware.
