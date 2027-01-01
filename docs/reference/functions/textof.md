[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **TextOf**

# TextOf

Reads the text of any control. This is the easiest way to get what was typed.

## Syntax

```c
String TextOf(UiControl control)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | For example form->text1. |

## Return value

The text of the control.

## Example

```c
String name = TextOf(form->text1);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ui_text](ui_text.md) · [ui_read](ui_read.md) · [CopyText](copytext.md)

---

← [Pause](pause.md) · [ui_text](ui_text.md) →
