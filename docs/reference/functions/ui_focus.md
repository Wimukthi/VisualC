[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_focus**

# ui_focus

Moves the keyboard focus to a control.

## Syntax

```c
void ui_focus(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | The control that should receive the keyboard. |

## Return value

None.

## Example

```c
ui_focus(form->text1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

---

← [ui_visible](ui_visible.md) · [ui_color](ui_color.md) →
