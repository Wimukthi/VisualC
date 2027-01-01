[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **RenameFile**

# RenameFile

Renames or moves a file or folder.

## Syntax

```c
int RenameFile(String from, String to)
```

## Parameters

| Name | Meaning |
|---|---|
| `from` | The present path. |
| `to` | The new path. |

## Return value

True when it worked.

## Example

```c
RenameFile(L"draft.txt", L"final.txt");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[FileCopy](filecopy.md)

---

← [FileCopy](filecopy.md) · [Kill](kill.md) →
