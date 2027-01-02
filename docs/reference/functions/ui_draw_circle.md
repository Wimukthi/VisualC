[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_draw_circle**

# ui_draw_circle

Draws a filled circle.

## Syntax

```c
void ui_draw_circle(UiControl control, double x, double y, double radius, int color)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A PictureBox. |
| `x` | The middle, counted from the left edge. |
| `y` | The middle, counted from the top edge. |
| `radius` | From the middle to the edge. |
| `color` | 0xRRGGBB. |

## Return value

None.

## Example

```c
ui_draw_circle(form->picture1, 100, 80, 30, 0xFFD040);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_draw_line](ui_draw_line.md) · [ui_draw_box](ui_draw_box.md)

---

← [ui_draw_line](ui_draw_line.md) · [ui_draw_box](ui_draw_box.md) →
