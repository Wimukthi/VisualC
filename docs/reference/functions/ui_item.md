[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_item**

# ui_item

Copies one item into an array. ItemOf does the same without an array.

## Syntax

```c
int ui_item(UiControl control, int index, wchar_t *text, int size)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |
| `index` | The number of the item. The first one is 0. |
| `text` | An array that receives the text. |
| `size` | The room in the array, in characters. |

## Return value

1 when the item exists.

## Example

```c
wchar_t item[100];
if (ui_item(form->list1, 0, item, 100)) ui_text(form->label1, item);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ItemOf](itemof.md)

---

← [ui_selected](ui_selected.md) · [CellOf](cellof.md) →
