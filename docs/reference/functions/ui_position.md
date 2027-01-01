[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_position**

# ui_position

Moves the thumb of a scroll bar.

## Syntax

```c
void ui_position(UiControl control, int value)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A scroll bar. |
| `value` | The new position. |

## Return value

None.

## Example

```c
ui_position(form->hscroll1, 50);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_value](ui_value.md) · [ui_range](ui_range.md)

---

← [ui_value](ui_value.md) · [ui_range](ui_range.md) →
