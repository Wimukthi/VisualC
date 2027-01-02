[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_mouse_down**

# ui_mouse_down

Tells whether the mouse button is held right now. Ask in a Timer to draw with the mouse.

## Syntax

```c
int ui_mouse_down(void)
```

## Return value

1 while the main mouse button is held, 0 otherwise.

## Example

```c
if (ui_mouse_down()) ui_draw_circle(form->picture1, ui_mouse_x(form->picture1), ui_mouse_y(form->picture1), 5, 0);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_mouse_x](ui_mouse_x.md)

---

← [ui_mouse_y](ui_mouse_y.md) · [ui_key_down](ui_key_down.md) →
