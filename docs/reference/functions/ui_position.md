[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_position**

# ui_position

Changes a control that holds a number.

## Syntax

```c
void ui_position(UiControl control, int value)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A Slider, NumberBox, ProgressBar or scroll bar. |
| `value` | The new value. |

## Return value

None.

## Example

```c
for (int i = 0; i <= 100 && Pause(0.05); i++) ui_position(form->progress1, i);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_value](ui_value.md) · [ui_range](ui_range.md)

---

← [ui_value](ui_value.md) · [ui_range](ui_range.md) →
