[Documentation](README.md) › **Menus, pictures, events and files**

# Menus, pictures, events and files

This page is about windowed programs. [Types of projects](project-types.md) describes console programs, DLLs, services and libraries.

## The project file

A project is a folder with a file that ends in `.visualc`. Open this file to open the project, or double-click it in Explorer. It is plain text:

```text
# A VisualC project. Open this file with VisualC.

name = Clock
version = 1.0.0
type = window
theme = windows
optimize = speed
warnings = high
warnings are errors = yes
debug symbols = no

form = Clock.form
form = Clock.Form2.form
start = Clock.form
source = helper.c
```

| File | Contents |
| --- | --- |
| `Clock.visualc` | The settings of the project and the names of its files |
| `Clock.form` | The window: its size, its controls and their properties |
| `Clock.c` | The code of this window |
| `Clock.state.h` | The variables of this window |
| `helper.c` | A source file you added |

All files of a project stand in the same folder, so give each project its own. Share or back up the whole folder. Programs without windows have `code` and `header` lines in place of `form`.

VisualC writes the project file when you save. **Project → Project Properties** changes the settings. You can also edit the file by hand while the project is closed, for example to give a form another name: change its line and rename its three files. If a line is wrong, VisualC tells you its number and opens nothing.

## Control options

The Properties window has every property of a control. **Project → More Properties** (Ctrl+Enter) shows the most used ones in one window. With several controls selected, the changes apply to all of them.

![The Control Options window](images/dlg-control.png)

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

![The Application Menu window](images/dlg-menu.png)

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

Set the Text of a PictureBox or Image to a PNG, JPEG, GIF, BMP or TIFF file. A relative path starts at the project folder. The build embeds the picture, so the exported program does not need the file. `ui_picture` loads another picture while the program runs. That file must accompany the program.

A **Button** has a [Picture](reference/properties.md#picture) property, and a form has an [Icon](designer.md#pictures-and-the-window-itself).

You can also [draw your own pictures](learn-c.md#drawing-and-games) with lines, circles and text.

## Additional source files

Open **Files ▾** beside the editor tabs and choose **Add source file**. Name it `helper.c` or `helper.h`. VisualC opens the file if it already exists in the project folder. Save writes it beside the form.

Every `.c` file in the list is compiled into the program. Include `ui.h` to use the `ui_` functions. Form sources can include your headers.

```c
#include "ui.h"
#include "helper.h"

int twice(int value) { return 2 * value; }
```

Mistakes are marked in every `.c` file while you type. Headers are checked together with the files that include them. Breakpoints work in form sources.

## Work in the background

Long work in an event handler freezes the window until it is done. Programs are ordinary C for Windows, so `CreateThread` and the other thread functions of `windows.h` are available for it. Keep these rules:

- Let only the handlers use the controls and the `ui_` functions. The thread stores its result in a variable and sets a flag with `InterlockedExchange`. A [Timer](reference/controls/timer.md) looks at the flag and shows the result.
- `Rnd`, `Dir`, `ErrorText` and the message boxes share data between threads. Use them in handlers only.
- Text made by functions such as `Concat` and `Format` is released after each handler, but never in your own threads. A thread that runs for a long time should use its own `wchar_t` arrays.

For short pauses [DoEvents](reference/functions/doevents.md) keeps the window alive without a thread.

## Arrange several controls

Drag a box around controls, or hold Ctrl or Shift and click them. The control you clicked last leads the group. Commands in the **Format** menu copy its edge or size to the others. **Space Evenly** keeps the outer two in place.

## Saving and recovery

- Save replaces all project files or none of them. If a file changed on disk after you opened it, VisualC asks before overwriting it.
- Unsaved work is copied to `build\recovery` once a minute. After a crash or power loss, the next start offers to restore it. Your project files change only when you save.
- **Project → Remove Form** deletes the current form. Later forms move down one number.
- **File → Recent Projects** lists the last eight.
- **File → Close Project** closes the project and keeps VisualC open. It asks first when something is not saved.

## Where programs run

A saved project runs in its own folder. Relative database, picture and file names start there. Version 0.1.0 started them in the VisualC folder, so move an older `Contacts.db` or similar file beside its project. An unsaved project still uses the VisualC folder.

## Older versions

Projects of version 0.2.0 and before have no project file. Choose **File → Open Project**, set the file type to Form and open the first form. Saving adds the project file. If the code has `#include "vb.h"`, change it to `vc.h`, and change names such as `vbInformation` to `vcInformation`. Older versions of VisualC cannot open the project after that.
