[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **StrComp**

# StrComp

Compares two texts. In C the == operator does not compare the letters, so use this function.

## Syntax

```c
int StrComp(String a, String b[, int compare])
```

## Parameters

| Name | Meaning |
|---|---|
| `a` | The first text. |
| `b` | The second text. |
| `compare` | vbTextCompare ignores the difference between capital and small letters. |

## Return value

0 when both are equal, -1 when a comes first, 1 when b comes first.

## Example

```c
if (StrComp(TextOf(form->text1), L"yes", vbTextCompare) == 0) MsgBox(L"Great!");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[InStr](instr.md)

---

← [Replace](replace.md) · [StrReverse](strreverse.md) →
