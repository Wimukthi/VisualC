[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_draw_text**

# ui_draw_text

Writes words into the picture.

## Syntax

```c
void ui_draw_text(UiControl control, double x, double y, String text, double size, int color)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A PictureBox. |
| `x` | The left edge. |
| `y` | The top edge. |
| `text` | The words to draw. |
| `size` | The height of the letters. |
| `color` | 0xRRGGBB. |

## Return value

None.

## Example

```c
ui_draw_text(form->picture1, 16, 12, Text(L"Points: %d", 3), 24, 0xFFFFFF);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[Text](text.md)

---

← [ui_draw_box](ui_draw_box.md) · [ui_width](ui_width.md) →
