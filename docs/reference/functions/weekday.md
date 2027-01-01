[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **Weekday**

# Weekday

Returns the day of the week.

## Syntax

```c
int Weekday(Date date)
```

## Parameters

| Name | Meaning |
|---|---|
| `date` | Any date. |

## Return value

1 for Sunday to 7 for Saturday. Names such as vbMonday are easier to read.

## Example

```c
if (Weekday(Today()) == vbFriday) MsgBox(L"Almost weekend!");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[WeekdayName](weekdayname.md)

---

← [Second](second.md) · [MonthName](monthname.md) →
