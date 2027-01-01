[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **Timer**

# Timer

Measures how long something takes.

## Syntax

```c
double Timer(void)
```

## Return value

The seconds since midnight, with decimals.

## Example

```c
double start = Timer();
/* work */
ui_text(form->label1, Text(L"%.2f seconds", Timer() - start));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Now](now.md)

---

← [TimeOfDay](timeofday.md) · [DateSerial](dateserial.md) →
