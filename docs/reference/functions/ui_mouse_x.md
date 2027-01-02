[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_mouse_x**

# ui_mouse_x

Tells where the mouse is.

## Syntax

```c
int ui_mouse_x(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | The control to measure from, usually a PictureBox. |

## Return value

The place from the left edge. It is negative left of the control.

## Example

```c
ui_draw_circle(form->picture1, ui_mouse_x(form->picture1), ui_mouse_y(form->picture1), 8, 0xFF4080);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_mouse_y](ui_mouse_y.md) · [ui_mouse_down](ui_mouse_down.md)

---

← [ui_height](ui_height.md) · [ui_mouse_y](ui_mouse_y.md) →
