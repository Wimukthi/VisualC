[Documentation](../../README.md) › [Reference](../../reference.md) › [ActiveX](../../reference.md#activex) › **ui_ax_event**

# ui_ax_event

Tells which event the component raised. Call it in the event handler of the control.

## Syntax

```c
long ui_ax_event(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | An ActiveX control. |

## Return value

The number of the event.

## Example

```c
ui_set_int(form->label1, (int)ui_ax_event(form->activex1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_ax_call](ui_ax_call.md)

---

← [ui_ax_call](ui_ax_call.md) · [ui_ax_dispatch](ui_ax_dispatch.md) →
