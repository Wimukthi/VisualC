[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **Now**

# Now

Returns the date and the time. Dates are numbers, so Now() + 1 is the same time tomorrow.

## Syntax

```c
Date Now(void)
```

## Return value

The current date and time.

## Example

```c
ui_text(form->label1, Format(Now(), L"Long Date"));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Today](today.md) · [TimeOfDay](timeofday.md) · [Format](format.md)

---

← [IIf](iif.md) · [Today](today.md) →
