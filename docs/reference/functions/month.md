[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **Month**

# Month

Returns the month of a date.

## Syntax

```c
int Month(Date date)
```

## Parameters

| Name | Meaning |
|---|---|
| `date` | Any date. |

## Return value

1 to 12.

## Example

```c
MonthName(Month(Now()))
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Year](year.md) · [Day](day.md) · [MonthName](monthname.md)

---

← [Year](year.md) · [Day](day.md) →
