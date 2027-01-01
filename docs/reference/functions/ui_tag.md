[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_tag**

# ui_tag

Reads the Tag property.

## Syntax

```c
const wchar_t *ui_tag(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | Any control. |

## Return value

The Tag text from the Properties window.

## Example

```c
ui_text(form->label1, ui_tag(form->button1));
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

---

← [ui_back](ui_back.md) · [ui_checked](ui_checked.md) →
