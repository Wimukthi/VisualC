[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ItemOf**

# ItemOf

Reads one item of a list.

## Syntax

```c
String ItemOf(UiControl control, int index)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |
| `index` | The number of the item. The first one is 0. |

## Return value

The text of the item, or an empty text.

## Example

```c
String size = ItemOf(form->combo1, ui_index(form->combo1));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ui_index](ui_index.md) · [ui_item](ui_item.md)

---

← [ui_key_down](ui_key_down.md) · [ui_add](ui_add.md) →
