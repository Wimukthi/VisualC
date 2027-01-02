[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_width**

# ui_width

Tells how wide a control is right now.

## Syntax

```c
int ui_width(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | Any control. |

## Return value

The width in the units of the form designer.

## Example

```c
ui_draw_circle(form->picture1, ui_width(form->picture1) / 2, 40, 20, 0xFFFFFF);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_height](ui_height.md)

---

← [ui_draw_text](ui_draw_text.md) · [ui_height](ui_height.md) →
