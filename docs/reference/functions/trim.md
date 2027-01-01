[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Trim**

# Trim

Removes the spaces that people often type by accident.

## Syntax

```c
String Trim(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |

## Return value

The text without spaces at both ends.

## Example

```c
String name = Trim(TextOf(form->text1));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[LTrim](ltrim.md) · [RTrim](rtrim.md)

---

← [Mid](mid.md) · [LTrim](ltrim.md) →
