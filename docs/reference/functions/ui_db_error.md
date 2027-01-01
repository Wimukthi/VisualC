[Documentation](../../README.md) › [Reference](../../reference.md) › [Database](../../reference.md#database) › **ui_db_error**

# ui_db_error

Explains why the last database call failed.

## Syntax

```c
const wchar_t *ui_db_error(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A Data control. |

## Return value

A sentence, or an empty text after success.

## Example

```c
ui_message(ui_db_error(form->data1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_db_save](ui_db_save.md)

---

← [ui_db_delete](ui_db_delete.md) · [ui_ax_set](ui_ax_set.md) →
