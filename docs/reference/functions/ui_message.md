[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ui_message**

# ui_message

Shows a message with an OK button. MsgBox offers more buttons and icons.

## Syntax

```c
void ui_message(const wchar_t *text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | The words to show. |

## Return value

None.

## Example

```c
ui_message(L"Saved.");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[MsgBox](msgbox.md) · [ui_ask](ui_ask.md)

---

← [PopupMenu](popupmenu.md) · [ui_ask](ui_ask.md) →
