[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **DoEvents**

# DoEvents

Lets the window react while a long loop is running.

## Syntax

```c
int DoEvents(void)
```

## Return value

False when the program is closing. Stop your work then.

## Example

```c
for (int i = 0; i < 100000 && DoEvents(); i++) ui_set_int(form->label1, i);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Pause](pause.md)

---

← [DeleteSetting](deletesetting.md) · [Pause](pause.md) →
