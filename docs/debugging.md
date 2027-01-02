[Documentation](README.md) › **Find bugs with the debugger**

# Find bugs with the debugger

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

## Read the Output panel

Output keeps a log with times: every step of a build, how long it took, how large the program is, when it started, how it ended, and how much time and memory it used. Values of variables appear here when the debugger stops.

![Output after a build and a run](images/log.png)

- **Ctrl+L** shows or hides it. Drag its upper edge to change its height.
- Double-click a line that names a file to go there.
- **Clear** empties the log.

## Mistakes with memory

**F5** without the debugger already stops at the line where a program uses memory in a wrong way, and explains why. See [Memory mistakes](memory.md).

## Problems the compiler finds

VisualC marks mistakes while you type and repairs many of them. [Write code](code-editor.md#catch-mistakes-while-you-type) shows how, and [Errors explained](errors.md) lists the explanations.

## Good to know

- The debugger works with programs built in the current session.
- Breakpoints use line numbers. Check their places after adding or removing lines.
- A stop inside Windows code has no line in your project. The call stack in Output shows how the program got there.
