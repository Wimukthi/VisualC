[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_set_number**

# ui_set_number

Shows a whole number without a sign. ui_set_int also shows negative numbers.

## Syntax

```c
void ui_set_number(UiControl control, unsigned value)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | For example form->label1. |
| `value` | The number to show. It cannot be negative. |

## Return value

None.

## Example

```c
ui_set_number(form->label1, ++form->state.count);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_set_int](ui_set_int.md)

---

← [ui_get_int](ui_get_int.md) · [ui_enable](ui_enable.md) →
