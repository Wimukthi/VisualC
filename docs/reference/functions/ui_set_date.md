[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_set_date**

# ui_set_date

Shows another date.

## Syntax

```c
void ui_set_date(UiControl control, double date)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A DatePicker or Calendar. |
| `date` | A date, for example Today() + 7. 0 empties a DatePicker. |

## Return value

None.

## Example

```c
ui_set_date(form->date1, DateSerial(2027, 12, 24));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_date](ui_date.md) · [DateSerial](dateserial.md)

---

← [ui_date](ui_date.md) · [ui_rich_format](ui_rich_format.md) →
