[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_draw_clear**

# ui_draw_clear

Fills the whole picture with one color. Games do this before they draw the next moment.

## Syntax

```c
void ui_draw_clear(UiControl control, int color)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A PictureBox. |
| `color` | 0xRRGGBB, for example 0x102040 for dark blue. |

## Return value

None.

## Example

```c
ui_draw_clear(form->picture1, 0x102040);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_draw_circle](ui_draw_circle.md)

---

← [ui_rich_save](ui_rich_save.md) · [ui_draw_line](ui_draw_line.md) →
