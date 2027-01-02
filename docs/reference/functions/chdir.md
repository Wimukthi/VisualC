[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **ChDir**

# ChDir

Changes the folder where relative paths start.

## Syntax

```c
int ChDir(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | An existing folder. |

## Return value

True when it worked.

## Example

```c
ChDir(AppPath());
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[CurDir](curdir.md)

---

← [CurDir](curdir.md) · [AppPath](apppath.md) →
