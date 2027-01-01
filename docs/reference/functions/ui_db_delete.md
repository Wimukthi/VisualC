[Documentation](../../README.md) › [Reference](../../reference.md) › [Database](../../reference.md#database) › **ui_db_delete**

# ui_db_delete

Deletes the current record.

## Syntax

```c
int ui_db_delete(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A Data control. |

## Return value

1 when it worked.

## Example

```c
if (ui_ask(L"Delete this record?")) ui_db_delete(form->data1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_db_save](ui_db_save.md)

---

← [ui_db_save](ui_db_save.md) · [ui_db_error](ui_db_error.md) →
