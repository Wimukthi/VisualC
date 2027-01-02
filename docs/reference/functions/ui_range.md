[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_range**

# ui_range

Changes the smallest and the largest value.

## Syntax

```c
void ui_range(UiControl control, int low, int high)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A Slider, NumberBox, ProgressBar or scroll bar. |
| `low` | The smallest value. |
| `high` | The largest value. |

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
