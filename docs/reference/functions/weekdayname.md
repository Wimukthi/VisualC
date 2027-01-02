[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **WeekdayName**

# WeekdayName

Returns the name of a day.

## Syntax

```c
String WeekdayName(int weekday)
```

## Parameters

| Name | Meaning |
|---|---|
| `weekday` | 1 for Sunday to 7 for Saturday. |

## Return value

The name in the language of Windows.

## Example

```c
WeekdayName(Weekday(Today()))
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Weekday](weekday.md)

---

← [MonthName](monthname.md) · [DateAdd](dateadd.md) →
