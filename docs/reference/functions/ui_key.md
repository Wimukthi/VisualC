[Documentation](../../README.md) › [Reference](../../reference.md) › [Forms](../../reference.md#forms) › **ui_key**

# ui_key

Tells which key was pressed. Call it in the On key event.

## Syntax

```c
int ui_key(void)
```

## Return value

The Windows code of the key. Letters and digits match their character, so the A key is 'A'.

## Example

```c
if (ui_key() == 'H') MsgBox(L"Help is on the way.");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_cancel](ui_cancel.md)

---

← [ui_cancel](ui_cancel.md) · [ui_db_move](ui_db_move.md) →
