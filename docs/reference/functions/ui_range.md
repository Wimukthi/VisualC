[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_range**

# ui_range

Changes the limits of a scroll bar.

## Syntax

```c
void ui_range(UiControl control, int low, int high)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A scroll bar. |
| `low` | The value at the left or top end. |
| `high` | The value at the right or bottom end. |

## Return value

None.

## Example

```c
ui_range(form->hscroll1, 1, 12);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_value](ui_value.md) · [ui_position](ui_position.md)

---

← [ui_position](ui_position.md) · [ui_picture](ui_picture.md) →
