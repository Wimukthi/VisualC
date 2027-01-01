[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **Rnd**

# Rnd

Returns a random number.

## Syntax

```c
double Rnd(void)
```

## Return value

A number from 0 up to, but not including, 1.

## Example

```c
if (Rnd() < 0.5) ui_text(form->label1, L"Heads");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[RandomInt](randomint.md) · [Randomize](randomize.md)

---

← [Round](round.md) · [RandomInt](randomint.md) →
