[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_text**

# ui_text

Changes the text of a control.

## Syntax

```c
void ui_text(UiControl control, const wchar_t *text)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | For example form->label1. |
| `text` | The new text. |

## Return value

None.

## Example

```c
ui_text(form->label1, L"Hello");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[TextOf](textof.md) · [ui_set_int](ui_set_int.md)

---

← [TextOf](textof.md) · [ui_read](ui_read.md) →
