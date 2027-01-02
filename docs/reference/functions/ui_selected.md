[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_selected**

# ui_selected

Tests one item of a list that allows several selected items.

## Syntax

```c
int ui_selected(UiControl control, int index)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A ListBox or ListView with Multi-select. |
| `index` | The number of the item. The first one is 0. |

## Return value

1 when the item is selected.

## Example

```c
for (int i = 0; i < ui_count(form->list1); i++)
    if (ui_selected(form->list1, i)) ui_add(form->list2, ItemOf(form->list1, i));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_index](ui_index.md) · [ui_count](ui_count.md)

---

← [ui_select](ui_select.md) · [ui_item](ui_item.md) →
