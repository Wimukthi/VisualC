[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **DateAdd**

# DateAdd

Moves a date. One month after 31 January is the last day of February.

## Syntax

```c
Date DateAdd(String interval, int count, Date date)
```

## Parameters

| Name | Meaning |
|---|---|
| `interval` | L"yyyy" years, L"q" quarters, L"m" months, L"ww" weeks, L"d" days, L"h" hours, L"n" minutes or L"s" seconds. |
| `count` | How many. Negative numbers go back. |
| `date` | The date to start from. |

## Return value

The new date.

## Example

```c
Date due = DateAdd(L"m", 1, Today());
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[DateDiff](datediff.md)

---

← [WeekdayName](weekdayname.md) · [DateDiff](datediff.md) →
