[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **CStr**

# CStr

Turns a number into text.

## Syntax

```c
String CStr(double value)
```

## Parameters

| Name | Meaning |
|---|---|
| `value` | Any number. |

## Return value

The number as text.

## Example

```c
ui_text(form->label1, CStr(2.5));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Format](format.md) · [Val](val.md)

---

← [IsNumeric](isnumeric.md) · [CInt](cint.md) →
