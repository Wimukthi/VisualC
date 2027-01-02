[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_height**

# ui_height

Tells how high a control is right now.

## Syntax

```c
int ui_height(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | Any control. |

## Return value

The height in the units of the form designer.

## Example

```c
ui_draw_box(form->picture1, 0, ui_height(form->picture1) - 10, 400, 10, 0x40C080);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_width](ui_width.md)

---

← [ui_width](ui_width.md) · [ui_mouse_x](ui_mouse_x.md) →
