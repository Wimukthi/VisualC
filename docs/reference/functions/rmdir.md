[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **RmDir**

# RmDir

Deletes an empty folder.

## Syntax

```c
int RmDir(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | An empty folder. |

## Return value

True when it worked.

## Example

```c
RmDir(L"backup");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[MkDir](mkdir.md) · [Kill](kill.md)

---

← [MkDir](mkdir.md) · [Dir](dir.md) →
