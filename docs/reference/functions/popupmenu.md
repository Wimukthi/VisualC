[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **PopupMenu**

# PopupMenu

Shows a menu beside the mouse and waits for a choice. Use it in the On right event of a control.

## Syntax

```c
int PopupMenu(String items)
```

## Parameters

| Name | Meaning |
|---|---|
| `items` | The lines of the menu, separated by |
| `. A single - draws a line between two items` | . A single - draws a line between two items. |

## Return value

The number of the chosen item, starting at 1, or 0 when nothing was chosen. Lines are not counted.

## Example

```c
switch (PopupMenu(L"Copy|Paste|-|Clear")) {
case 1: MsgBox(L"Copy"); break;
case 3: ui_text(form->text1, L""); break;
}
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[MsgBox](msgbox.md)

---

← [SoundBeep](soundbeep.md) · [ui_message](ui_message.md) →
