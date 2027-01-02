[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **CellOf**

# CellOf

Reads one cell of a table.

## Syntax

```c
String CellOf(UiControl control, int row, int column)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A ListView. |
| `row` | The number of the row. The first one is 0. |
| `column` | The number of the column. The first one is 0. |

## Return value

The text of the cell, or an empty text.

## Example

```c
int row = ui_index(form->listview1);
if (row >= 0) ui_text(form->label1, CellOf(form->listview1, row, 1));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ui_set_cell](ui_set_cell.md) · [ui_index](ui_index.md)

---

← [ui_item](ui_item.md) · [ui_set_cell](ui_set_cell.md) →
