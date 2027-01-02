[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_draw_line**

# ui_draw_line

Draws a smooth line with round ends.

## Syntax

```c
void ui_draw_line(UiControl control, double x1, double y1, double x2, double y2, int color, double width)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A PictureBox. |
| `x1` | The start, counted from the left edge. |
| `y1` | The start, counted from the top edge. |
| `x2` | The end, from the left. |
| `y2` | The end, from the top. |
| `color` | 0xRRGGBB. |
| `width` | How thick the line is. |

## Return value

None.

## Example

```c
ui_draw_line(form->picture1, 20, 20, 200, 120, 0xFF8040, 4);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_draw_circle](ui_draw_circle.md) · [ui_mouse_x](ui_mouse_x.md)

---

← [ui_draw_clear](ui_draw_clear.md) · [ui_draw_circle](ui_draw_circle.md) →
