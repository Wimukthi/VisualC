[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Text**

# Text

Builds a text from a pattern and values.

## Syntax

```c
String Text(String format, ...)
```

## Parameters

| Name | Meaning |
|---|---|
| `format` | Text with places for values: %d for a whole number, %.2f for a number with two decimals, %ls for text. |
| `...` | One value for each place, in the same order. |

## Return value

The finished text.

## Example

```c
ui_text(form->label1, Text(L"%ls has %d points", L"Ada", 42));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Concat](concat.md) · [Format](format.md)

---

← [ui_save_file](ui_save_file.md) · [Concat](concat.md) →
