[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_cell**

# ui_cell

Copies one cell into an array. CellOf does the same without an array.

## Syntax

```c
int ui_cell(UiControl control, int row, int column, wchar_t *text, int size)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A ListView. |
| `row` | The number of the row. The first one is 0. |
| `column` | The number of the column. The first one is 0. |
| `text` | An array that receives the text. |
| `size` | The room in the array, in characters. |

## Return value

1 when the cell exists.

## Example

```c
wchar_t name[80];
if (ui_cell(form->listview1, 0, 0, name, 80)) ui_text(form->label1, name);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[CellOf](cellof.md)

---

← [ui_set_cell](ui_set_cell.md) · [ui_add_child](ui_add_child.md) →
