[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_visible**

# ui_visible

Shows or hides a control.

## Syntax

```c
void ui_visible(UiControl control, int on)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | The control to change. |
| `on` | 1 to show it, 0 to hide it. |

## Return value

None.

## Example

```c
ui_visible(form->label1, ui_checked(form->check1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_enable](ui_enable.md)

---

← [ui_enable](ui_enable.md) · [ui_focus](ui_focus.md) →
