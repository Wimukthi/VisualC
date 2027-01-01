[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Left**

# Left

Returns the first characters of a text.

## Syntax

```c
String Left(String text, int count)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |
| `count` | How many characters to take. |

## Return value

The characters from the beginning.

## Example

```c
Left(L"VisualC", 6)   /* Visual */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Right](right.md) · [Mid](mid.md)

---

← [Len](len.md) · [Right](right.md) →
