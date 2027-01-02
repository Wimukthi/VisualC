[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_mouse_y**

# ui_mouse_y

Tells where the mouse is.

## Syntax

```c
int ui_mouse_y(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | The control to measure from, usually a PictureBox. |

## Return value

The place from the top edge. It is negative above the control.

## Example

```c
int y = ui_mouse_y(form->picture1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_mouse_x](ui_mouse_x.md) · [ui_mouse_down](ui_mouse_down.md)

---

← [ui_mouse_x](ui_mouse_x.md) · [ui_mouse_down](ui_mouse_down.md) →
