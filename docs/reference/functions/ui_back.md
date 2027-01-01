[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_back**

# ui_back

Changes the color behind the text.

## Syntax

```c
void ui_back(UiControl control, int color)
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
ui_back(form->label1, 0xFFF0A0);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_color](ui_color.md) · [ShowColor](showcolor.md)

---

← [ui_color](ui_color.md) · [ui_tag](ui_tag.md) →
