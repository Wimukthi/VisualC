[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_get_int**

# ui_get_int

Reads a whole number from a control and checks it at the same time.

## Syntax

```c
int ui_get_int(UiControl control, int *value)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | For example form->text1. |
| `value` | The address of a variable that receives the number. |

## Return value

1 when the text is a whole number, 0 otherwise.

## Example

```c
int age;
if (ui_get_int(form->text1, &age)) ui_set_int(form->label1, age + 1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_set_int](ui_set_int.md) · [Val](val.md)

---

← [ui_set_int](ui_set_int.md) · [ui_set_number](ui_set_number.md) →
