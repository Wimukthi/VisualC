[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **TimeSerial**

# TimeSerial

Builds a time from its parts.

## Syntax

```c
Date TimeSerial(int hour, int minute, int second)
```

## Parameters

| Name | Meaning |
|---|---|
| `hour` | 0 to 23. |
| `minute` | 0 to 59. |
| `second` | 0 to 59. |

## Return value

The time. Add it to a date.

## Example

```c
Date start = Today() + TimeSerial(18, 30, 0);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[DateSerial](dateserial.md)

---

← [DateSerial](dateserial.md) · [DateValue](datevalue.md) →
