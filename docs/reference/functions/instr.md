[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **InStr**

# InStr

Finds one text inside another.

## Syntax

```c
int InStr([int start, ]String text, String find[, int compare])
```

## Parameters

| Name | Meaning |
|---|---|
| `start` | Where to begin. Leave it out to begin at the first character. It is required with compare. |
| `text` | The text to search. |
| `find` | The text to look for. |
| `compare` | vcTextCompare ignores the difference between capital and small letters. |

## Return value

The position of the first match, or 0 without a match. The first character is 1.

## Example

```c
if (InStr(TextOf(form->text1), L"@") == 0) MsgBox(L"That is not an e-mail address.");
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[InStrRev](instrrev.md) · [Replace](replace.md) · [Mid](mid.md)

---

← [StrConv](strconv.md) · [InStrRev](instrrev.md) →
