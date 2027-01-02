[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **Hour**

# Hour

Returns the hour.

## Syntax

```c
int Hour(Date date)
```

## Parameters

| Name | Meaning |
|---|---|
| `date` | A date or a time. |

## Return value

0 to 23.

## Example

```c
if (Hour(Now()) < 12) ui_text(form->label1, L"Good morning");
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Minute](minute.md) · [Second](second.md)

---

← [Day](day.md) · [Minute](minute.md) →
