[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **DateDiff**

# DateDiff

Counts the time between two dates.

## Syntax

```c
int DateDiff(String interval, Date from, Date to)
```

## Parameters

| Name | Meaning |
|---|---|
| `interval` | The same letters as in DateAdd. |
| `from` | The first date. |
| `to` | The second date. |

## Return value

How many of them lie between the dates.

## Example

```c
DateDiff(L"d", Today(), DateSerial(2027, 12, 31))
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[DateAdd](dateadd.md)

---

← [DateAdd](dateadd.md) · [ReadText](readtext.md) →
