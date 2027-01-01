[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Join**

# Join

Joins an array of texts.

## Syntax

```c
String Join(String *parts, int count, String separator)
```

## Parameters

| Name | Meaning |
|---|---|
| `parts` | The texts to join. |
| `count` | How many there are. |
| `separator` | The text to put between them. |

## Return value

All parts in one piece.

## Example

```c
String days[] = { L"Mon", L"Tue", L"Wed" };
ui_text(form->label1, Join(days, 3, L", "));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Split](split.md) · [Concat](concat.md)

---

← [Split](split.md) · [CopyText](copytext.md) →
