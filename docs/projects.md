# Menus, pictures, events and source files

[Guide](README.md) · [Settings](settings.md) · [Debugging](debugging.md) · [Reference](reference.md)

## Control options

Select a control and press **Ctrl+Enter**, or choose **Project → More Properties**. With several controls selected, the appearance options apply to all of them.

| Option | Effect |
| --- | --- |
| Enabled, Visible, Read only | The state when the form opens. Change the first two later with `ui_enable` and `ui_visible`. |
| Font size, Bold text, Text color, Text alignment | Empty fields follow the application theme. |
| Tab position | Controls with low numbers come first. The others keep their stacking order. |
| Gets focus, Loses focus, Double-click | The name of a C function. VisualC adds it to the form source if it is missing. |

## Form events

Double-click the empty form to edit its Load event. **Project → Form Options** has the others.

| Event | Notes |
| --- | --- |
| Load | Runs after the controls exist. |
| Close | Call `ui_cancel()` to keep the window open. |
| Resize | Runs after anchored controls have moved. |
| Key press | `ui_key()` returns the virtual key. Call `ui_cancel()` to keep the key from the focused control. |

```c
void form_close(Main *form)
{
    if (form->state.count && !ui_ask(L"Discard the count?")) ui_cancel();
}
```

## Application menu

Choose **Project → Application Menu** and type one line per entry. Menu names start the line. Items are indented. Put a shortcut in brackets and the C function after `>`.

```text
&File
  &Open… [Ctrl+O] > open_click
  -
  E&xit > exit_click
&Help
  &About [F1] > about_click
```

An ampersand marks the Alt key letter. A single hyphen draws a separator. Shortcuts need Ctrl, Alt or a function key.

## Pictures

Set the Text of a PictureBox or Image to a PNG, JPG or BMP file. A relative path starts at the project folder. The build embeds the picture, so the exported program does not need the file. `ui_picture` loads another picture while the program runs. That file must accompany the program.

## Additional source files

Open **Files ▾** beside the editor tabs and choose **Add source file**. Name it `helper.c` or `helper.h`. VisualC opens the file if it already exists in the project folder. Save writes it beside the form.

Every `.c` file in the list is compiled into the program. Include `ui.h` to use the `ui_` functions. Form sources can include your headers.

```c
#include "ui.h"
#include "helper.h"

int twice(int value) { return 2 * value; }
```

Breakpoints and live analysis cover form sources. Compiler messages cover every file.

## Arrange several controls

Drag a box around controls, or hold Ctrl or Shift and click them. The control you clicked last leads the group. Commands in the **Format** menu copy its edge or size to the others. **Space Evenly** keeps the outer two in place.

## Saving and recovery

- Save replaces all project files or none of them. If a file changed on disk after you opened it, VisualC asks before overwriting it.
- Unsaved work is copied to `build\recovery` once a minute. After a crash or power loss, the next start offers to restore it. Your project files change only when you save.
- **Project → Remove Form** deletes the current form. Later forms move down one number.
- **File → Recent Projects** lists the last eight.

## Where programs run

A saved project runs in its own folder. Relative database, picture and file names start there. Version 0.1.0 started them in the VisualC folder, so move an older `Contacts.db` or similar file beside its project. An unsaved project still uses the VisualC folder.

## Older versions

VisualC opens projects from older versions unchanged. Version 0.1.0 cannot open a project that uses the features on this page.
