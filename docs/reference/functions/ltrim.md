[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **LTrim**

# LTrim

Removes leading spaces.

## Syntax

```c
String LTrim(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |

## Return value

The text without spaces at the beginning.

## Example

```c
LTrim(L"   word")   /* word */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Trim](trim.md) · [RTrim](rtrim.md)

---

← [Trim](trim.md) · [RTrim](rtrim.md) →
