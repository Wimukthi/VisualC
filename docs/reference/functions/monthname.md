[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **MonthName**

# MonthName

Returns the name of a month.

## Syntax

```c
String MonthName(int month)
```

## Parameters

| Name | Meaning |
|---|---|
| `month` | 1 to 12. |

## Return value

The name in the language of Windows.

## Example

```c
MonthName(1)   /* January */
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Month](month.md)

---

← [Weekday](weekday.md) · [WeekdayName](weekdayname.md) →
