[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_value**

# ui_value

Reads a scroll bar.

## Syntax

```c
int ui_value(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A scroll bar. |

## Return value

The position of the thumb.

## Example

```c
ui_set_int(form->label1, ui_value(form->hscroll1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_position](ui_position.md) · [ui_range](ui_range.md)

---

← [ui_check](ui_check.md) · [ui_position](ui_position.md) →
