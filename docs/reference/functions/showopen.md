[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ShowOpen**

# ShowOpen

Shows the Windows dialog for opening a file. The file must exist.

## Syntax

```c
String ShowOpen(String filter)
```

## Parameters

| Name | Meaning |
|---|---|
| `filter` | Pairs of a name and a pattern, separated by bars. |

## Return value

The full path of the chosen file, or an empty text after Cancel.

## Example

```c
String file = ShowOpen(L"Text files|*.txt|All files|*.*");
if (Len(file)) ui_text(form->memo1, ReadText(file));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ShowSave](showsave.md) · [ShowFolder](showfolder.md) · [ReadText](readtext.md)

---

← [InputCancelled](inputcancelled.md) · [ShowSave](showsave.md) →
