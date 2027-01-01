[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **Dir**

# Dir

Starts a search for files. Call DirNext for the next one.

## Syntax

```c
String Dir(String pattern)
```

## Parameters

| Name | Meaning |
|---|---|
| `pattern` | For example C:\\Photos\\*.jpg. |

## Return value

The name of the first match, or an empty text.

## Example

```c
for (String name = Dir(L"*.txt"); Len(name); name = DirNext())
    ui_add(form->list1, name);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[DirNext](dirnext.md) · [FileExists](fileexists.md)

---

← [RmDir](rmdir.md) · [DirNext](dirnext.md) →
