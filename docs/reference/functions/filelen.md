[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **FileLen**

# FileLen

Returns the size of a file.

## Syntax

```c
double FileLen(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | An existing file. |

## Return value

The size in bytes.

## Example

```c
Format(FileLen(L"photo.png") / 1024, L"#,##0 \"KB\"")
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[FileDateTime](filedatetime.md)

---

← [FolderExists](folderexists.md) · [FileDateTime](filedatetime.md) →
