[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ShowSave**

# ShowSave

Shows the Windows dialog for saving a file. It asks before replacing an existing file and adds the extension of the first pattern.

## Syntax

```c
String ShowSave(String filter, String name)
```

## Parameters

| Name | Meaning |
|---|---|
| `filter` | Pairs of a name and a pattern, separated by bars. |
| `name` | The suggested file name. |

## Return value

The full path, or an empty text after Cancel.

## Example

```c
String file = ShowSave(L"Text files|*.txt", L"notes.txt");
if (Len(file)) WriteText(file, TextOf(form->memo1));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ShowOpen](showopen.md) · [WriteText](writetext.md)

---

← [ShowOpen](showopen.md) · [ShowFolder](showfolder.md) →
