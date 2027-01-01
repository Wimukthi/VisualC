# From an event to a breakpoint

[Guide](README.md) · [Settings](settings.md) · [Commands and C declarations](reference.md)

![Editor showing the two click handlers, syntax colors, folding and line numbers](images/editor.png)

## Inspect a handler

Double-click **Add one** in the startup example. The generated form structure contains a handle for each named control and a per-form `MainState`. The count persists in that structure while the window is open.

```c
void add_click(Main *form)
{
    ui_set_number(form->total, ++form->state.count);
}
```

1. Click the left gutter on the `ui_set_number` line or press F9. The small plus and minus controls on the right of the gutter fold blocks.
2. Press Ctrl+F5, then click **Add one** in the compiled app. VisualC should pause at the marked statement.
3. Inspect Output, step over with F10, or step into with F11. F5 continues and Shift+F5 stops the program. If a program ignores the request, VisualC offers to end it after three seconds. During a build Shift+F5 cancels the build.
4. If the program crashes, VisualC stops at the failing handler. Output names the exception and the address. Runs without the debugger report the exit code in the status bar.
5. Rebuild after editing. Breakpoints use line numbers, so check their positions after adding or removing lines.

## Navigate and diagnose

| Shortcut | Result |
| --- | --- |
| Ctrl+Space | Show suggestions. Select with arrows, accept with Tab or Enter. |
| Ctrl+Shift+Space | Request parameter information. Look for brackets around the active argument in the status bar. |
| Ctrl+K | Show type information at the caret. |
| F12 | Go to a definition or show an external declaration location. |
| Shift+F12 | List references in this form and state header. Double-click a result in Output to navigate. |
| Ctrl+Shift+D | Run a semantic check. MSVC reports the final build diagnostics. |
| Ctrl+H, Ctrl+G | Replace text, go to a line. |
| Ctrl+F, F3, Shift+F3 | Search the document, move forward, or move backward. |
| Ctrl+Shift+M, Ctrl+Shift+F, Ctrl+Shift+U | Toggle a block, fold top-level blocks, or expand everything. |

Code analysis reads unsaved edits and generated declarations for the active translation unit. It loads libclang on demand. Local completions remain available if that service cannot load. Folding uses a lexical pass and expands on editing or changing documents. The debugger targets native apps built in the current session. DbgEng and compatible Windows symbols must be available.
