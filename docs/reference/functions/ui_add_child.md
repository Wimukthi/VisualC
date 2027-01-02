[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_add_child**

# ui_add_child

Adds an item below another item of a tree.

## Syntax

```c
int ui_add_child(UiControl control, int parent, const wchar_t *text)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A TreeView. |
| `parent` | The number of the item that receives the new one. Items are counted from top to bottom. |
| `text` | The text of the new item. |

## Return value

The number of the new item, or -1 when it failed.

## Example

```c
int fruit = ui_add(form->tree1, L"Fruit");
ui_add_child(form->tree1, fruit, L"Apple");
ui_expand(form->tree1, fruit, 1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_add](ui_add.md) · [ui_expand](ui_expand.md)

---

← [ui_cell](ui_cell.md) · [ui_expand](ui_expand.md) →
