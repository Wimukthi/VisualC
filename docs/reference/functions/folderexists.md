[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **FolderExists**

# FolderExists

Checks for a folder.

## Syntax

```c
int FolderExists(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | The folder to look for. |

## Return value

True when the folder exists.

## Example

```c
if (!FolderExists(L"backup")) MkDir(L"backup");
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[FileExists](fileexists.md) · [MkDir](mkdir.md)

---

← [FileExists](fileexists.md) · [FileLen](filelen.md) →
