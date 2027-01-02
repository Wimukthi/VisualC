[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **FileDateTime**

# FileDateTime

Returns when a file was changed.

## Syntax

```c
Date FileDateTime(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | An existing file. |

## Return value

The date and time of the last change.

## Example

```c
Format(FileDateTime(L"notes.txt"), L"Long Date")
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[FileLen](filelen.md)

---

← [FileLen](filelen.md) · [FileCopy](filecopy.md) →
