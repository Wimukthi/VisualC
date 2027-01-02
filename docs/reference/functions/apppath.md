[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **AppPath**

# AppPath

Returns the folder that contains the running program. Use it to keep files beside the program.

## Syntax

```c
String AppPath(void)
```

## Return value

The folder of your program.

## Example

```c
String file = Concat(AppPath(), L"\\notes.txt");
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[CurDir](curdir.md)

---

← [ChDir](chdir.md) · [ErrorText](errortext.md) →
