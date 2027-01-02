[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_count**

# ui_count

Counts the items of a list.

## Syntax

```c
int ui_count(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |

## Return value

The number of items.

## Example

```c
for (int i = 0; i < ui_count(form->list1); i++)
    AppendText(L"list.txt", Concat(ItemOf(form->list1, i), vcCrLf));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ItemOf](itemof.md)

---

← [ui_clear](ui_clear.md) · [ui_index](ui_index.md) →
