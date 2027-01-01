[Documentation](../../README.md) › [Reference](../../reference.md) › [Dates and times](../../reference.md#dates-and-times) › **DateValue**

# DateValue

Reads a date from a text. Check it with IsDate first.

## Syntax

```c
Date DateValue(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | A date written the way this computer writes dates, or as 2027-01-31. |

## Return value

The date, or 0 when the text is not a date.

## Example

```c
Date birthday = DateValue(TextOf(form->text1));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[IsDate](isdate.md) · [DateSerial](dateserial.md)

---

← [TimeSerial](timeserial.md) · [IsDate](isdate.md) →
