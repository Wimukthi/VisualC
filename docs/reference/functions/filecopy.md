[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **FileCopy**

# FileCopy

Copies a file.

## Syntax

```c
int FileCopy(String from, String to)
```

## Parameters

| Name | Meaning |
|---|---|
| `from` | The file to copy. |
| `to` | The path of the copy. An existing file is replaced. |

## Return value

True when it worked.

## Example

```c
FileCopy(L"notes.txt", L"backup\\notes.txt");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[RenameFile](renamefile.md) · [Kill](kill.md)

---

← [FileDateTime](filedatetime.md) · [RenameFile](renamefile.md) →
