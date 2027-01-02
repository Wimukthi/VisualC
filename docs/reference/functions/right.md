[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Right**

# Right

Returns the last characters of a text.

## Syntax

```c
String Right(String text, int count)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |
| `count` | How many characters to take. |

## Return value

The characters from the end.

## Example

```c
Right(L"photo.png", 3)   /* png */
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Left](left.md) · [Mid](mid.md)

---

← [Left](left.md) · [Mid](mid.md) →
