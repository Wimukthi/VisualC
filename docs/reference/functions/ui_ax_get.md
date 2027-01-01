[Documentation](../../README.md) › [Reference](../../reference.md) › [ActiveX](../../reference.md#activex) › **ui_ax_get**

# ui_ax_get

Reads a property of an ActiveX component.

## Syntax

```c
int ui_ax_get(UiControl control, const wchar_t *property, wchar_t *text, int size)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | An ActiveX control. |
| `property` | The name of the property. |
| `text` | An array that receives the value. |
| `size` | The room in the array, in characters. |

## Return value

1 when it worked.

## Example

```c
wchar_t value[100];
if (ui_ax_get(form->activex1, L"Value", value, 100)) ui_text(form->label1, value);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_ax_set](ui_ax_set.md)

---

← [ui_ax_set](ui_ax_set.md) · [ui_ax_call](ui_ax_call.md) →
