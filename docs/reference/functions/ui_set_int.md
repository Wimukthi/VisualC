[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_set_int**

# ui_set_int

Shows a whole number in a control.

## Syntax

```c
void ui_set_int(UiControl control, int value)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | For example form->label1. |
| `value` | The number to show. |

## Return value

None.

## Example

```c
ui_set_int(form->label1, 42);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_get_int](ui_get_int.md) · [ui_text](ui_text.md)

---

← [ui_read](ui_read.md) · [ui_get_int](ui_get_int.md) →
