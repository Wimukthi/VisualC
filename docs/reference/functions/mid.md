[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Mid**

# Mid

Returns a part of a text.

## Syntax

```c
String Mid(String text, int start[, int count])
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |
| `start` | The position of the first character. The first one is 1. |
| `count` | How many characters to take. Leave it out for the rest. |

## Return value

The characters from the middle.

## Example

```c
Mid(L"2027-01-31", 6, 2)   /* 01 */
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Left](left.md) · [Right](right.md) · [InStr](instr.md)

---

← [Right](right.md) · [Trim](trim.md) →
