[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **StrConv**

# StrConv

Changes the case of a text. vcProperCase starts every word with a capital letter.

## Syntax

```c
String StrConv(String text, int conversion)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |
| `conversion` | vcUpperCase, vcLowerCase or vcProperCase. |

## Return value

The changed text.

## Example

```c
StrConv(L"ada lovelace", vcProperCase)   /* Ada Lovelace */
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[UCase](ucase.md) · [LCase](lcase.md)

---

← [LCase](lcase.md) · [InStr](instr.md) →
