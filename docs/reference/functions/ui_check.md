[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_check**

# ui_check

Changes a check box or radio button.

## Syntax

```c
void ui_check(UiControl control, int on)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A check box or a radio button. |
| `on` | 1 to set the mark, 0 to remove it. |

## Return value

None.

## Example

```c
ui_check(form->check1, 1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_checked](ui_checked.md)

---

← [ui_checked](ui_checked.md) · [ui_value](ui_value.md) →
