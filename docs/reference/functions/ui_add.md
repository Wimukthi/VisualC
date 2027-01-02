[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_add**

# ui_add

Adds an item to a list.

## Syntax

```c
int ui_add(UiControl control, const wchar_t *text)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |
| `text` | The text of the new item. In a ListView a tab, \t, separates the cells. In a TreeView each > in front moves the item one level down. |

## Return value

The number of the new item, or -1 when it failed.

## Example

```c
ui_add(form->list1, TextOf(form->text1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_remove](ui_remove.md) · [ui_clear](ui_clear.md) · [ui_add_child](ui_add_child.md)

---

← [ItemOf](itemof.md) · [ui_remove](ui_remove.md) →
