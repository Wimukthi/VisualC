[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ui_ask**

# ui_ask

Asks a question with Yes and No buttons.

## Syntax

```c
int ui_ask(const wchar_t *question)
```

## Parameters

| Name | Meaning |
|---|---|
| `question` | A question that can be answered with yes or no. |

## Return value

1 for Yes, 0 for No.

## Example

```c
if (ui_ask(L"Start again?")) ui_set_int(form->label1, 0);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[MsgBox](msgbox.md) · [ui_message](ui_message.md)

---

← [ui_message](ui_message.md) · [ui_open_file](ui_open_file.md) →
