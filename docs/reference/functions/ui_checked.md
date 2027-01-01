[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_checked**

# ui_checked

Reads a check box or radio button.

## Syntax

```c
int ui_checked(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A check box or a radio button. |

## Return value

1 when it is checked, 0 otherwise.

## Example

```c
if (ui_checked(form->check1)) ui_text(form->label1, L"With milk");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_check](ui_check.md)

---

← [ui_tag](ui_tag.md) · [ui_check](ui_check.md) →
