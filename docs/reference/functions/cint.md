[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **CInt**

# CInt

Rounds a number to a whole one of type int.

## Syntax

```c
int CInt(double value)
```

## Parameters

| Name | Meaning |
|---|---|
| `value` | Any number. |

## Return value

The nearest whole number.

## Example

```c
int count = CInt(Val(TextOf(form->text1)));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Round](round.md) · [Int](int.md) · [Fix](fix.md)

---

← [CStr](cstr.md) · [Hex](hex.md) →
