[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_color**

# ui_color

Changes the color of the text.

## Syntax

```c
void ui_color(UiControl control, int color)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | The control to change. |
| `color` | 0xRRGGBB, or -1 to follow the theme again. |

## Return value

None.

## Example

```c
ui_color(form->label1, balance < 0 ? 0xD02030 : -1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_back](ui_back.md) · [ShowColor](showcolor.md)

---

← [ui_focus](ui_focus.md) · [ui_back](ui_back.md) →
