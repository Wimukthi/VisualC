[Documentation](../../README.md) › [Reference](../../reference.md) › [Forms](../../reference.md#forms) › **ui_close**

# ui_close

Closes a form. The program ends with its startup form.

## Syntax

```c
void ui_close(int form)
```

## Parameters

| Name | Meaning |
|---|---|
| `form` | The number of the form. Form1 is 1. |

## Return value

None.

## Example

```c
ui_close(1);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_show](ui_show.md) · [ui_cancel](ui_cancel.md)

---

← [ui_show](ui_show.md) · [ui_cancel](ui_cancel.md) →
