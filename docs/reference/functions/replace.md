[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Replace**

# Replace

Replaces every match in a text.

## Syntax

```c
String Replace(String text, String find, String with)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | The text to change. |
| `find` | The text to look for. |
| `with` | The text that takes its place. |

## Return value

The changed text.

## Example

```c
Replace(L"1,50", L",", L".")   /* 1.50 */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[InStr](instr.md)

---

← [InStrRev](instrrev.md) · [StrComp](strcomp.md) →
