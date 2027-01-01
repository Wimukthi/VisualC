[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Len**

# Len

Counts the characters of a text. Use it to test for an empty text.

## Syntax

```c
int Len(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |

## Return value

The number of characters.

## Example

```c
if (!Len(TextOf(form->text1))) MsgBox(L"Please enter a name.");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Trim](trim.md)

---

← [Concat](concat.md) · [Left](left.md) →
