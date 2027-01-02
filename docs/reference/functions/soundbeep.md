[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **SoundBeep**

# SoundBeep

Plays the standard Windows sound.

## Syntax

```c
void SoundBeep(void)
```

## Return value

None.

## Example

```c
if (!IsNumeric(TextOf(form->text1))) SoundBeep();
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[MsgBox](msgbox.md)

---

← [ShowColor](showcolor.md) · [ui_message](ui_message.md) →
