[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **IsNumeric**

# IsNumeric

Checks typed text before you calculate with it.

## Syntax

```c
int IsNumeric(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |

## Return value

True when the whole text is a number.

## Example

```c
if (!IsNumeric(TextOf(form->text1))) MsgBox(L"Please enter a number.");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Val](val.md)

---

← [Val](val.md) · [CStr](cstr.md) →
