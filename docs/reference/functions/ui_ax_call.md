[Documentation](../../README.md) › [Reference](../../reference.md) › [ActiveX](../../reference.md#activex) › **ui_ax_call**

# ui_ax_call

Calls a method of an ActiveX component.

## Syntax

```c
int ui_ax_call(UiControl control, const wchar_t *method, const wchar_t *value)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | An ActiveX control. |
| `method` | The name of the method. |
| `value` | One value to pass along as text, or NULL for none. |

## Return value

1 when it worked.

## Example

```c
ui_ax_call(form->activex1, L"Refresh", NULL);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_ax_set](ui_ax_set.md)

---

← [ui_ax_get](ui_ax_get.md) · [ui_ax_event](ui_ax_event.md) →
