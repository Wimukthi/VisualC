[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_enable**

# ui_enable

Allows or blocks the use of a control.

## Syntax

```c
void ui_enable(UiControl control, int on)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | The control to change. |
| `on` | 1 to enable it, 0 to make it gray. |

## Return value

None.

## Example

```c
ui_enable(form->button1, Len(TextOf(form->text1)) > 0);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_visible](ui_visible.md)

---

← [ui_set_number](ui_set_number.md) · [ui_visible](ui_visible.md) →
