[Documentation](../../README.md) › [Reference](../../reference.md) › [ActiveX](../../reference.md#activex) › **ui_ax_dispatch**

# ui_ax_dispatch

Gives advanced code direct access to an ActiveX component.

## Syntax

```c
void *ui_ax_dispatch(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | An ActiveX control. |

## Return value

Its IDispatch pointer. Do not release it.

## Example

```c
IDispatch *object = ui_ax_dispatch(form->activex1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_ax_call](ui_ax_call.md)

---

← [ui_ax_event](ui_ax_event.md)
