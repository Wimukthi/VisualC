[Documentation](../../README.md) › [Reference](../../reference.md) › [Database](../../reference.md#database) › **ui_db_new**

# ui_db_new

Starts an empty record. Fill the bound controls and call ui_db_save.

## Syntax

```c
int ui_db_new(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A Data control. |

## Return value

1 when it worked.

## Example

```c
ui_db_new(form->data1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_db_save](ui_db_save.md)

---

← [ui_db_move](ui_db_move.md) · [ui_db_save](ui_db_save.md) →
