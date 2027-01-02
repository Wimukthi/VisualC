[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_draw_box**

# ui_draw_box

Draws a filled rectangle.

## Syntax

```c
void ui_draw_box(UiControl control, double x, double y, double width, double height, int color)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A PictureBox. |
| `x` | The left edge. |
| `y` | The top edge. |
| `width` | How wide it is. |
| `height` | How high it is. |
| `color` | 0xRRGGBB. |

## Return value

None.

## Example

```c
ui_draw_box(form->picture1, 20, 200, 80, 12, 0x40C080);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_draw_circle](ui_draw_circle.md)

---

← [ui_draw_circle](ui_draw_circle.md) · [ui_draw_text](ui_draw_text.md) →
