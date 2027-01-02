[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **IIf**

# IIf

Chooses between two values in one line.

## Syntax

```c
IIf(test, yes, no)
```

## Parameters

| Name | Meaning |
|---|---|
| `test` | A condition. |
| `yes` | The value when the condition is true. |
| `no` | The value otherwise. |

## Return value

One of the two values.

## Example

```c
ui_text(form->label1, IIf(score >= 50, L"Passed", L"Try again"));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

---

← [Randomize](randomize.md) · [Now](now.md) →
