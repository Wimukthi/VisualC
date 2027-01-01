> Historical proposal from before the interactive designer. See [README](README.md) for the current implementation.

# VisualC • A visual IDE for C

**Product target** — A first-time user can draw a window, double-click a button, write one line of C and run a native app within five minutes. Measure this on a clean Windows machine, including the first build. The user should never have to choose a compiler, configure a linker, allocate a string or learn a window procedure to complete that task.

**Implemented today** — VisualC opens its own [C source](ide/Main.c) in an editable native window. Save, build a second VisualC, run the counter or switch the theme. The shell, form generator, application runtime and bootstrap program are all C17. Windows command files invoke the native compiler and linker. No managed runtime or managed build tools are required.

**Design target** — The visual designer, full project editor, language services and debugger described below are planned. The prototype edits one file and builds two known projects.

## Building VisualC with VisualC

1. From the project root run **bootstrap.cmd** with the x64 MSVC C tools and Windows SDK on the environment path. The local fallback in toolchain.cmd points to this workstation’s installed tools. On another machine use an x64 developer command prompt and launch the IDE from that environment.
2. The small [bootstrap program](bootstrap.c) links the [C build engine](build.c). It generates Main.ui.h from [the IDE form](ide/Main.form) and compiles the editor, runtime and that same build engine into build/seed/VisualC.exe.
3. Open the seed and press **Build VisualC**. It saves the editor buffer and builds build/next/VisualC.exe. Open that copy to build build/verify/VisualC.exe. Separate directories keep the active executable intact. Keep the original seed until the replacement passes tests.
4. Run **check.cmd** for the automated sequence. It also compares the two generated headers, builds the counter and runs native tests. This verifies regeneration and compilation across generations. It does not guarantee bit-identical executables.

VisualC hosts its own build. MSVC still translates C to machine code. There is no need to write a C compiler to meet this goal. Keep the bootstrap small, keep generated files disposable and keep the build engine callable without the graphical shell. For the next milestone, replace the two fixed recipes with project files and compile asynchronously with a diagnostic stream, cancellation and a separate output directory per build. Use the same project loader for VisualC and user applications.

## Shared desktop behavior

[The runtime](runtime.c) and [application manifest](visualc.manifest) belong to the IDE and every generated application. Treat theme, DPI and accessibility as part of the control contract.

- **Appearance** — Follow the Windows app theme by default. The IDE cycles through Auto, Light and Dark. Update the palette on setting changes and give high contrast priority. Apply the palette to the canvas, text, edit surface and buttons. Request a matching DWM title bar on supported Windows versions. Windows still controls standard dialogs, scrollbars and system chrome. Persist the override per user in the release.
- **Scaling** — Declare Per-Monitor V2 before window creation. Keep dimensions in 96-DPI logical units. Recreate fonts on DPI changes, apply the suggested window rectangle and recompute every child from its original bounds. The editor stretches on both axes and the status strip stays at the bottom. A future designer must convert pointer coordinates back into logical units before storing them.
- **Accessibility** — Keep native keyboard navigation, visible focus and access keys. Require accessible names, screen-reader testing and high-contrast screenshots before adding each new control. Respect reduced-motion preferences and system text scaling as separate settings from monitor DPI.
- **Acceptance** — Automated tests check the manifest context, theme cycling, loaded source and button and font dimensions under simulated 100%, 125%, 150%, 200% and return-to-100% transitions. Manually verify mixed-monitor moves, taskbar changes, high contrast, system dialogs and text clipping on actual hardware before release.

## The first five minutes

New Project opens a blank, runnable form with a single **Run ▶ F5** button in the toolbar. A second template opens the finished counter. Save to a local draft automatically. Ask for a project name and destination on Save As.

~~~text
  Counter        [ Design | Code ]       ▶ Run   ■ Stop    Undo   Redo
 ────────────────────────────────────────────────────────────────────────
  Toolbox           Main.form                              Properties
  [ Search… ]        ┌─ Click counter ──────────────┐       Button • add
                     │                              │       Name    add
  ↖ Select           │              0               │       Text    Add one
  T Label            │                              │       Enabled ✓
  ▣ Button           │  ┌──────────┐  ┌──────────┐  │       Layout  ▸
  ▤ Text box         │  │ Add one  │  │  Reset   │  │       Events
  ☑ Check box        │  └──────────┘  └──────────┘  │       Click   add_click ↗
  ◷ Timer            └──────────────────────────────┘
 ────────────────────────────────────────────────────────────────────────
  Main  ▾    3 controls                         Problems 0    Output
~~~

1. Drag a Label onto the form or press Enter on its toolbox item to place it at the next free position. Name it **total**. Drag a Button below it. Type **Add one** directly on the button. Suggest the name **add** and keep it stable when the caption changes.
2. Double-click the button. Open Code with the caret inside a generated function stub. The selectors above the editor read **add ▾ / Click ▾**. Double-click again to return to the same function. F7 switches views while preserving the selected control.
3. For a first exercise, type `ui_set_number(form->total, 1);`. Offer a **Set label value** completion that fills the call and selects the number. Hovering over `form->total` highlights the label in Design. The control picker filters by the argument's expected type.
4. Press F5. Start a separate executable with a debugger attached. Stop returns focus to the last edit. For a counter, use **Add form variable → count → unsigned integer** and replace 1 with `++form->state.count`. The IDE shows the actual C declaration and explains that each new form starts at zero.

Keep the project tree, build log and advanced properties collapsed until needed. Put the first actionable error beside its source. For example, “Main has no control named totl. Use total?” offers a previewable fix and an expandable original compiler message.

## Architecture and ownership

Use C17 and the Win32 Unicode API throughout the IDE and generated apps. Share controls and layout code. Keep the platform boundary in runtime.c and move per-window resources into window-owned state before supporting multiple forms. External compiler, language server and debugger processes can be replaced independently.

~~~text
 C17 shell ── Design canvas / Inspector / Events / C editor
     │             commands and immutable document snapshots
     ▼
 Project core ── form schema, control catalog, validation, undo, file changes
     ├── preview host.exe ── layout + native controls ── pixels and hit boxes
     ├── visualc generate ── .ui.h + .ui.c + source map
     │                       ├── clangd ── completions and references
     │                       └── compiler + linker ← user C + runtime
     └── run controller ── debugger adapter ── application.exe
~~~

| Component | Contract |
| --- | --- |
| Project core | Owns one versioned model per form. All edits, including inspector edits, are undoable commands against stable IDs. One drag produces one undo entry. |
| Control catalog | Defines defaults, property editors, constraints, supported events, callback signatures, C types and native factories. Use it for both toolbox and code generation. |
| Designer | Draws selection handles and snap guides over a preview. Routes pointer and keyboard input to design commands. Provides multi-select, align, distribute, duplicate, tab order and keyboard nudging. |
| Preview host | Receives validated form data over local IPC. Creates standard controls with the same C layout engine, fonts and DPI settings as the app. Returns a bitmap and control rectangles keyed by ID and revision. Discard stale replies. Never load project code during design. Restart the host on failure. |
| C editor | Extend the native edit control or implement a C text surface with DirectWrite and clangd over LSP. Maintain generated headers for the current valid snapshot and compile_commands.json for the exact target. Offer snippets, go-to-handler and inline diagnostics. |
| Build and run | A CLI owns generation and compilation so IDE and command-line builds agree. Capture diagnostics, map generated locations to controls, and launch only the executable from the successful requested build. Debug via DAP with breakpoints, locals, watch and step over. |

**Distribution decision.** Prototype with installed MSVC. For a self-contained release, validate a pinned LLVM-MinGW toolchain with clangd and an LLDB adapter on a clean machine. Verify redistribution terms, debug symbols, stepping, Unicode paths and runtime dependencies before committing to that bundle. Keep MSVC as an optional detected profile. Avoid package downloads during first Run.

## Project files and safe editing

~~~text
Counter/
  Counter.visualc          project version, startup form, target, source list
  Main.form         designer-owned layout and event bindings
  Main.c                 user-owned handlers and logic
  state.h                user-owned per-instance fields
  assets/                project-relative resources
  .visualc/build/          disposable generated code, maps, objects and executable
~~~

The [sample form](Counter/Main.form) stores one control per line with type, name, x, y, width, height, anchors, callback and caption. A dash means no anchors or no callback. The prototype uses names as identity. In the full schema each control has a persistent ID, editable C name, type, text, bounds and optional event bindings. Bind by control ID and event to a C function symbol. Control order may change without changing identity. Names must be unique within a form and valid non-reserved C identifiers. The form document owns geometry. The C file owns behavior. Never parse C to reconstruct geometry.

- **Create handler** — Resolve the binding against the current editor buffer. Navigate to an existing definition, offer a compatible unbound function, or insert a new stub at file scope. Commit the buffer edit and binding together. If indexing is incomplete or ambiguous, show choices before inserting anything.
- **Rename** — Keep the ID and handler symbol. Use clangd references to preview edits to the generated member's uses in user files. Regenerate the header from the new name. Flag unresolved macro uses. Apply the whole change as one undoable transaction.
- **Delete** — Remove the control and binding. Preserve the function and list references that need attention. Copying a control creates a fresh ID and a unique name with no handler by default.
- **Save and recover** — Track disk versions and unsaved buffers. Stage writes with a recovery journal for multi-file changes. Detect external edits before replacing files. Preserve unknown properties, back up before migration and open newer unsupported schemas read-only.
- **Generate** — Validate first, generate into a staging directory and publish a complete revision atomically. Escape all literals. Record generated spans against form ID, control ID and property. Keep the last valid header for completion during incomplete edits. Block Run on invalid current inputs.

## The C programming model

~~~c
#include "Main.ui.h"

void add_click(Main *form)
{
    form->state.count++;
    ui_set_number(form->total, form->state.count);
}
~~~

The generated header declares Main with a MainState value and named control handles. The generated implementation creates windows, routes native notifications and supplies the entry point. Control IDs in native messages are private implementation details. No custom C syntax or preprocessor language is required.

For production, provide distinct opaque handle types for labels, text boxes and buttons. Supply checked helpers for common jobs such as reading a number, setting text, displaying a message, opening a file and starting a timer. Return explicit status for fallible operations. Use UTF-8 in user code and convert at the Win32 boundary. Copy text passed to setters before returning. Read into caller-owned buffers with explicit capacity and truncation reporting.

Each form instance owns zero-initialized state and all child controls. Create controls before Load. Run events on the UI thread. Defer destruction until the current callback unwinds. Cancel timers and invalidate outstanding work on close. Background tasks post results through an instance token checked on the UI thread. Warn on long handlers and offer a worker template. Keep advanced native interop in a separate opt-in header.

## Layout that stays simple

Store bounds in 96-DPI logical units. Start with a fixed-size window and snap to edges, baselines and equal gaps. When resizing is enabled, default to top-left anchoring. Opposite anchors stretch a control, a single far anchor preserves the far margin. Offer horizontal and vertical stacks for repeated rows. Store constraints relative to the original parent size so repeated resizing cannot accumulate rounding errors. Show clipping, overlap and missing keyboard labels in Design. Test the same forms at 100%, 150% and 200% scaling with longer translated captions.

## Delivery gates

1. **Native loop** — Generate a counter from a form file. Compile, click twice, reset and rebuild without changing handwritten files. The current prototype covers this slice.
2. **Usable designer** — Blank form, Label, Button, TextBox, CheckBox, Timer, inspector, snapping, undo, save/reopen, double-click handlers and F5. Test with five first-time users. Aim for four completing the first exercise unaided in five minutes.
3. **Reliable editing** — Add completion, rename, source-mapped errors, crash recovery and debugger controls. Test unsaved edits, duplicate events, a missing handler, failed compilation and a crashing program.
4. **Distributable apps** — Add multiple forms, menus, dialogs, layout containers, resources and Release export. Verify a standalone app on a machine without the IDE or a development SDK.

## Current limits

The prototype targets Windows x64 with a recent Windows SDK. Use trusted local forms only. The compact form reader supports one window, 128 controls, single-token ASCII titles and Label, Button and Edit. Generation emits a header with a binding table for the shared runtime. The proposed source maps, full validation and multi-form support are future work. Builds currently run synchronously. Close a previously launched output before rebuilding that same target. The IDE does not yet include the drag-and-drop canvas.

[Counter source](Counter/Main.c) · [Counter executable](build/counter/Counter.exe) · [Test script](check.cmd)
