[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Concat**

# Concat

Joins texts. C has no & operator for text, so this function takes its place.

## Syntax

```c
String Concat(String first, ...)
```

## Parameters

| Name | Meaning |
|---|---|
| `first` | The first text. |
| `...` | More texts, as many as you need. |

## Return value

All texts in one piece.

## Example

```c
ui_text(form->label1, Concat(L"Hello ", TextOf(form->text1), L"!"));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Text](text.md) · [Join](join.md)

---

← [Text](text.md) · [Len](len.md) →
