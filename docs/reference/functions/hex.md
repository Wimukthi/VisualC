[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **Hex**

# Hex

Writes a number with the digits 0 to F.

## Syntax

```c
String Hex(int value)
```

## Parameters

| Name | Meaning |
|---|---|
| `value` | A whole number. |

## Return value

The number in base 16.

## Example

```c
Hex(255)   /* FF */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Oct](oct.md)

---

← [CInt](cint.md) · [Oct](oct.md) →
