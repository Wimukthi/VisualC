[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **DateSerial**

# DateSerial

Builds a date from its parts.

## Syntax

```c
Date DateSerial(int year, int month, int day)
```

## Parameters

| Name | Meaning |
|---|---|
| `year` | For example 2027. |
| `month` | 1 to 12. Larger numbers continue in the next year. |
| `day` | 1 to 31. Larger numbers continue in the next month, and 0 is the last day of the previous one. |

## Return value

The date.

## Example

```c
Date last = DateSerial(2027, 3, 0);   /* 28 February */
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[TimeSerial](timeserial.md) · [DateValue](datevalue.md)

---

← [Timer](timer.md) · [TimeSerial](timeserial.md) →
