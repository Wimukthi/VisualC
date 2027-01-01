[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **Pause**

# Pause

Waits without freezing the window.

## Syntax

```c
int Pause(double seconds)
```

## Parameters

| Name | Meaning |
|---|---|
| `seconds` | How long to wait, for example 0.5. |

## Return value

False when the program is closing.

## Example

```c
ui_text(form->label1, L"Ready...");
if (Pause(1.5)) ui_text(form->label1, L"Go!");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[DoEvents](doevents.md)

---

← [DoEvents](doevents.md) · [TextOf](textof.md) →
