[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **MsgBox**

# MsgBox

Shows a message and waits until a button is pressed.

## Syntax

```c
int MsgBox(String text[, int buttons[, String title]])
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | The words to show. vbCrLf starts a new line. |
| `buttons` | Which buttons and icon to show. Add one button set and one icon, for example vbYesNo + vbQuestion. Leave it out for a plain OK button. |
| `title` | The title of the box. Leave it out to use the title of your program. |

## Return value

The button that was pressed: vbOK, vbCancel, vbAbort, vbRetry, vbIgnore, vbYes or vbNo.

## Example

```c
if (MsgBox(L"Delete this entry?", vbYesNo + vbQuestion) == vbYes)
    ui_clear(form->list1);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[InputBox](inputbox.md) · [ui_ask](ui_ask.md) · [ui_message](ui_message.md)

---

[InputBox](inputbox.md) →
