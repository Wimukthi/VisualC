[Documentation](../../README.md) › [Reference](../../reference.md) › [Forms](../../reference.md#forms) › **ui_cancel**

# ui_cancel

Keeps the window open. Call it in the On close event. In the On key event it hides the key from the controls.

## Syntax

```c
void ui_cancel(void)
```

## Return value

None.

## Example

```c
if (MsgBox(L"Close without saving?", vbYesNo) == vbNo) ui_cancel();
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_close](ui_close.md) · [ui_key](ui_key.md)

---

← [ui_close](ui_close.md) · [ui_key](ui_key.md) →
