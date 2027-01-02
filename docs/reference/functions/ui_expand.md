[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_expand**

# ui_expand

Opens or closes a branch of a tree.

## Syntax

```c
void ui_expand(UiControl control, int index, int on)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A TreeView. |
| `index` | The number of the item, or -1 for all. |
| `on` | 1 opens the branch, 0 closes it. |

## Return value

None.

## Example

```c
ui_expand(form->tree1, -1, 1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_add_child](ui_add_child.md)

---

← [ui_add_child](ui_add_child.md) · [ui_show](ui_show.md) →
