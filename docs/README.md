# VisualC guide

[Download](https://github.com/Wimukthi/VisualC/releases/latest) · [Install](installation.md) · [Projects](projects.md) · [Settings](settings.md) · [Debugging](debugging.md) · [Reference](reference.md) · [Development](development.md)

![VisualC form designer](images/designer.png)

## Your first app

Start VisualC and press **F5**. The sample opens in its own window. Click **Add one** twice, then **Reset**. Close that window and double-click **Add one** on the design surface. The editor selects its handler. Press **F7** to return to the form.

### Build a switch

1. Choose **File → New Project**. Drag a **Label** and a **CheckBox** onto the form. Leave their names as `label1` and `check1`.
2. In Properties set the label text to **Off** and the checkbox text to **Enable**. Press Enter after editing a property.
3. Double-click the checkbox. Replace the generated `(void)form;` line with this statement.

```c
ui_text(form->label1, ui_checked(form->check1) ? L"On" : L"Off");
```

4. Press **F5**. Click the box or tab to it and press Space. The caption should change with the checkmark.
5. Press **Ctrl+S** and save as `Switch.form` in a writable project directory. Keep `Switch.c` and `Switch.state.h` alongside it.
6. Open **Project → Project Properties**. Set the export name to `Switch` and choose an appearance. Use **File → Make Application.exe** to export.

Here is the dark control test application with an active checkbox, two radio options, an edit field, and two lists.

![Dark controls in an application compiled with VisualC](images/controls.png)

## Work on larger forms

| Goal | Action |
| --- | --- |
| Make room for another panel | Double-click its title to float it. Double-click again to dock. |
| Select an obscured control | Select the name in Document Outline below the toolbox. |
| Align precisely | Use arrows to move, Shift+arrows to resize and Alt+drag to bypass the grid. |
| Resize with the window | Set Anchor to `x` for width, `y` for height or `xy` for both. Use `r` and `b` to follow the right and bottom edges. |
| Arrange a group | Drag a box around the controls, then use the Format menu. |
| Add a second window | Press Ctrl+M. Call `ui_show(2);` from a handler. Use `ui_close(2);` to hide it. |
| Recover a panel | Choose it under View or use Window → Reset Window Layout. |

## Build the IDE from inside itself

Choose **File → Open VisualC Source**. In Project Explorer, click **Designer forms ▾** to [design the IDE’s own interface](designing-visualc.md). Press F5 to launch a rebuilt copy. [Explore the self-hosting workflow](development.md).

## Learn from the examples

- **[Clock](../Examples/Clock.form)** demonstrates timers, a second form and slider events. Open the first form file. Keep all six files together.
- **[Contacts](../Examples/Contacts.form)** creates a SQLite database beside the project. Enter a test record, save, restart and verify it. Read the [binding guide](../README.md#sqlite-data-binding) before connecting existing data.
- **[ActiveX](../README.md#activex)** explains registration, Automation calls and event limits. Only load controls you trust. Form design uses a placeholder.

## Read next

[Menus, pictures, events and source files](projects.md) · [Editor and debugger](debugging.md) · [IDE and app preferences](settings.md) · [All controls, commands and API declarations](reference.md) · [Native toolchain and tests](development.md)
