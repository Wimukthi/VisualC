[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ShowFolder**

# ShowFolder

Shows the Windows dialog for choosing a folder.

## Syntax

```c
String ShowFolder(String title)
```

## Parameters

| Name | Meaning |
|---|---|
| `title` | The title of the dialog. |

## Return value

The full path of the folder, or an empty text after Cancel.

## Example

```c
String folder = ShowFolder(L"Where are your pictures?");
if (Len(folder)) ui_directory(form->files1, Concat(folder, L"\\*.jpg"), 0);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ShowOpen](showopen.md) · [ui_directory](ui_directory.md)

---

← [ShowSave](showsave.md) · [ShowColor](showcolor.md) →
