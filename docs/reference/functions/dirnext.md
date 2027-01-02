[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **DirNext**

# DirNext

Continues the search that Dir started.

## Syntax

```c
String DirNext(void)
```

## Return value

The next name, or an empty text at the end.

## Example

```c
for (String name = Dir(L"*.txt"); Len(name); name = DirNext())
    ui_add(form->list1, name);
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Dir](dir.md)

---

← [Dir](dir.md) · [CurDir](curdir.md) →
