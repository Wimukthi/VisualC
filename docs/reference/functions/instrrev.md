[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **InStrRev**

# InStrRev

Finds one text inside another, starting at the end.

## Syntax

```c
int InStrRev(String text, String find)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | The text to search. |
| `find` | The text to look for. |

## Return value

The position of the last match, or 0 without a match.

## Example

```c
String path = L"C:\\Photos\\cat.png";
String name = Mid(path, InStrRev(path, L"\\") + 1);   /* cat.png */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[InStr](instr.md)

---

← [InStr](instr.md) · [Replace](replace.md) →
