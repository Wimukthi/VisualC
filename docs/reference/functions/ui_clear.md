[Documentation](../../README.md) › [Reference](../../reference.md) › [Lists](../../reference.md#lists) › **ui_clear**

# ui_clear

Removes all items from a list.

## Syntax

```c
void ui_clear(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A control with items: ListBox, ComboBox, ListView, TreeView, TabControl or StatusBar. |

## Return value

None.

## Example

```c
ui_clear(form->list1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_add](ui_add.md) · [ui_remove](ui_remove.md)

---

← [ui_remove](ui_remove.md) · [ui_count](ui_count.md) →
