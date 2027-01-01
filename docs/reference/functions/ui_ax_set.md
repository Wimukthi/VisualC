[Documentation](../../README.md) › [Reference](../../reference.md) › [ActiveX](../../reference.md#activex) › **ui_ax_set**

# ui_ax_set

Changes a property of an ActiveX component.

## Syntax

```c
int ui_ax_set(UiControl control, const wchar_t *property, const wchar_t *value)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | An ActiveX control. |
| `property` | The name of the property. |
| `value` | The new value as text. |

## Return value

1 when it worked.

## Example

```c
ui_ax_set(form->activex1, L"Value", L"50");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_ax_get](ui_ax_get.md) · [ui_ax_call](ui_ax_call.md)

---

← [ui_db_error](ui_db_error.md) · [ui_ax_get](ui_ax_get.md) →
