[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_set_cell**

# ui_set_cell

Changes one cell of a table, one item of a list or one part of a status bar.

## Syntax

```c
int ui_set_cell(UiControl control, int row, int column, const wchar_t *text)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items. |
| `row` | The number of the item. The first one is 0. |
| `column` | The number of the column. Use 0 for everything except a ListView. |
| `text` | The new text. |

## Return value

1 when it worked.

## Example

```c
ui_set_cell(form->statusbar1, 0, 0, L"Saved");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[CellOf](cellof.md) · [ui_cell](ui_cell.md)

---

← [CellOf](cellof.md) · [ui_cell](ui_cell.md) →
