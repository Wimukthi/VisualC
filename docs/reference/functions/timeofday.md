[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **TimeOfDay**

# TimeOfDay

Returns the time without the date.

## Syntax

```c
Date TimeOfDay(void)
```

## Return value

The time as a part of a day.

## Example

```c
Format(TimeOfDay(), L"hh:nn:ss")
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Now](now.md) · [Timer](timer.md)

---

← [Today](today.md) · [Timer](timer.md) →
