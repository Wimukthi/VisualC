[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **RandomInt**

# RandomInt

Returns a random whole number, for example to roll a die.

## Syntax

```c
int RandomInt(int low, int high)
```

## Parameters

| Name | Meaning |
|---|---|
| `low` | The smallest possible number. |
| `high` | The largest possible number. |

## Return value

A whole number from low to high.

## Example

```c
ui_set_int(form->label1, RandomInt(1, 6));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Rnd](rnd.md) · [Randomize](randomize.md)

---

← [Rnd](rnd.md) · [Randomize](randomize.md) →
