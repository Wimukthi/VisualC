[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **InputCancelled**

# InputCancelled

Tells whether the last InputBox was closed with Cancel.

## Syntax

```c
int InputCancelled(void)
```

## Return value

True after Cancel, False after OK.

## Example

```c
String age = InputBox(L"Your age?");
if (InputCancelled()) return;
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[InputBox](inputbox.md)

---

← [InputBox](inputbox.md) · [ShowOpen](showopen.md) →
