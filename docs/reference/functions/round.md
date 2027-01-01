[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **Round**

# Round

Rounds to the nearest value. A half always moves away from zero, as taught in school.

## Syntax

```c
double Round(double value[, int digits])
```

## Parameters

| Name | Meaning |
|---|---|
| `value` | Any number. |
| `digits` | How many decimals to keep. Leave it out for none. |

## Return value

The rounded number.

## Example

```c
Round(2.345, 2)   /* 2.35 */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Int](int.md) · [Fix](fix.md) · [Format](format.md)

---

← [Fix](fix.md) · [Rnd](rnd.md) →
