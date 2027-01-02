[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_select**

# ui_select

Selects an item.

## Syntax

```c
int ui_select(UiControl control, int index)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |
| `index` | The number of the item, or -1 for none. |

## Return value

1 when it worked.

## Example

```c
ui_select(form->combo1, 0);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_index](ui_index.md) · [ui_selected](ui_selected.md)

---

← [ui_index](ui_index.md) · [ui_selected](ui_selected.md) →
