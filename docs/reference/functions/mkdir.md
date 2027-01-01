[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **MkDir**

# MkDir

Creates a folder.

## Syntax

```c
int MkDir(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | The folder to create. |

## Return value

True when it worked.

## Example

```c
MkDir(L"backup");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[RmDir](rmdir.md) · [FolderExists](folderexists.md)

---

← [Kill](kill.md) · [RmDir](rmdir.md) →
