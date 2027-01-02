[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **Val**

# Val

Reads a number from a text. Reading stops at the first character that does not belong to it. The decimal sign is always a point.

## Syntax

```c
double Val(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Text that starts with a number. |

## Return value

The number, or 0 when there is none.

## Example

```c
double price = Val(TextOf(form->text1));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[IsNumeric](isnumeric.md) · [CStr](cstr.md)

---

← [Format](format.md) · [IsNumeric](isnumeric.md) →
