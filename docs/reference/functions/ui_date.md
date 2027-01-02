[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_date**

# ui_date

Reads the chosen date.

## Syntax

```c
double ui_date(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A DatePicker or Calendar. |

## Return value

The chosen date, or 0 when there is none. Format, Year and the other date functions accept it.

## Example

```c
ui_text(form->label1, Format(ui_date(form->date1), L"Long Date"));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_set_date](ui_set_date.md) · [Format](format.md) · [DateDiff](datediff.md)

---

← [ui_directory](ui_directory.md) · [ui_set_date](ui_set_date.md) →
