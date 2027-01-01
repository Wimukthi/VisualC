[Documentation](../../README.md) › [Reference](../../reference.md) › [Database](../../reference.md#database) › **ui_db_move**

# ui_db_move

Moves to another record.

## Syntax

```c
int ui_db_move(UiControl control, int step)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A Data control. |
| `step` | 1 for the next record, -1 for the previous one. |

## Return value

1 when it moved.

## Example

```c
ui_db_move(form->data1, 1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_db_save](ui_db_save.md) · [ui_db_new](ui_db_new.md)

---

← [ui_key](ui_key.md) · [ui_db_new](ui_db_new.md) →
