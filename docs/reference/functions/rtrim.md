[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **RTrim**

# RTrim

Removes trailing spaces.

## Syntax

```c
String RTrim(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |

## Return value

The text without spaces at the end.

## Example

```c
RTrim(L"word   ")   /* word */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Trim](trim.md) · [LTrim](ltrim.md)

---

← [LTrim](ltrim.md) · [UCase](ucase.md) →
