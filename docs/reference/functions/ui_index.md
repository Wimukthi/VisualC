[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_index**

# ui_index

Tells which item is selected.

## Syntax

```c
int ui_index(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |

## Return value

The number of the selected item, or -1 without a selection. The first item is 0.

## Example

```c
if (ui_index(form->list1) < 0) MsgBox(L"Choose something first.");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_select](ui_select.md) · [ItemOf](itemof.md)

---

← [ui_count](ui_count.md) · [ui_select](ui_select.md) →
