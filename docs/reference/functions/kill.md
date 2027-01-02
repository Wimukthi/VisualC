[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **Kill**

# Kill

Deletes one file for good. It does not go to the Recycle Bin.

## Syntax

```c
int Kill(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | The file to delete. |

## Return value

True when it worked.

## Example

```c
if (MsgBox(L"Delete notes.txt?", vcYesNo) == vcYes) Kill(L"notes.txt");
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[RmDir](rmdir.md)

---

← [RenameFile](renamefile.md) · [MkDir](mkdir.md) →
