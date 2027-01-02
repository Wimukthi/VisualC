[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **IsDate**

# IsDate

Checks typed text before you calculate with it.

## Syntax

```c
int IsDate(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | Any text. |

## Return value

True when the text is a date.

## Example

```c
if (!IsDate(TextOf(form->text1))) MsgBox(L"Please enter a date.");
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[DateValue](datevalue.md)

---

← [DateValue](datevalue.md) · [Year](year.md) →
