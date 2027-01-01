[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **Today**

# Today

Returns the date without the time.

## Syntax

```c
Date Today(void)
```

## Return value

Today at midnight.

## Example

```c
int left = DateDiff(L"d", Today(), DateSerial(2027, 12, 24));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Now](now.md)

---

← [Now](now.md) · [TimeOfDay](timeofday.md) →
