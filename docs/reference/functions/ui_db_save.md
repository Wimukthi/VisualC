[Documentation](../../README.md) › [Reference](../../reference.md) › [Database](../../reference.md#database) › **ui_db_save**

# ui_db_save

Stores the bound controls in the current record.

## Syntax

```c
int ui_db_save(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A Data control. |

## Return value

1 when it worked. ui_db_error tells why it failed.

## Example

```c
if (!ui_db_save(form->data1)) ui_message(ui_db_error(form->data1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_db_error](ui_db_error.md) · [ui_db_new](ui_db_new.md)

---

← [ui_db_new](ui_db_new.md) · [ui_db_delete](ui_db_delete.md) →
