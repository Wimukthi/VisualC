[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **Randomize**

# Randomize

Chooses the sequence of random numbers. You only need it when you want to repeat one.

## Syntax

```c
void Randomize(int seed)
```

## Parameters

| Name | Meaning |
|---|---|
| `seed` | The same number gives the same sequence each time. 0 starts an unpredictable one. |

## Return value

None.

## Example

```c
Randomize(7);
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Rnd](rnd.md) · [RandomInt](randomint.md)

---

← [RandomInt](randomint.md) · [IIf](iif.md) →
