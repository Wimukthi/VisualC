[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ShowColor**

# ShowColor

Shows the Windows color dialog.

## Syntax

```c
int ShowColor(int start)
```

## Parameters

| Name | Meaning |
|---|---|
| `start` | The color selected at the beginning, for example 0x3070C0. |

## Return value

The chosen color as 0xRRGGBB, or -1 after Cancel.

## Example

```c
int color = ShowColor(0x3070C0);
if (color >= 0) ui_back(form->label1, color);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ui_color](ui_color.md) · [ui_back](ui_back.md)

---

← [ShowFolder](showfolder.md) · [SoundBeep](soundbeep.md) →
