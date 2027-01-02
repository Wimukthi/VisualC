[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_remove**

# ui_remove

Removes one item from a list.

## Syntax

```c
int ui_remove(UiControl control, int index)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |
| `index` | The number of the item. The first one is 0. |

## Return value

1 when it worked.

## Example

```c
ui_remove(form->list1, ui_index(form->list1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_add](ui_add.md) · [ui_clear](ui_clear.md)

---

← [ui_add](ui_add.md) · [ui_clear](ui_clear.md) →
