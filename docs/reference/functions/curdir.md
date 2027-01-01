[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **CurDir**

# CurDir

Returns the folder where relative paths start.

## Syntax

```c
String CurDir(void)
```

## Return value

The current folder.

## Example

```c
ui_text(form->label1, CurDir());
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ChDir](chdir.md) · [AppPath](apppath.md)

---

← [DirNext](dirnext.md) · [ChDir](chdir.md) →
