[Documentation](../../README.md) › [Reference](../../reference.md) › [Forms](../../reference.md#forms) › **ui_show**

# ui_show

Opens another form of the project, or brings it to the front.

## Syntax

```c
int ui_show(int form)
```

## Parameters

| Name | Meaning |
|---|---|
| `form` | The number of the form. Form1 is 1. |

## Return value

1 when the form exists.

## Example

```c
ui_show(2);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_close](ui_close.md)

---

← [ui_expand](ui_expand.md) · [ui_close](ui_close.md) →
