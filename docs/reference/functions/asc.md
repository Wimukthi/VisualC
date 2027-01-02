[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Asc**

# Asc

Returns the number of the first character.

## Syntax

```c
int Asc(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |

## Return value

The Unicode number, or 0 for an empty text.

## Example

```c
Asc(L"A")   /* 65 */
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Chr](chr.md)

---

← [Chr](chr.md) · [Split](split.md) →
