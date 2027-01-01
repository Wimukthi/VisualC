[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **ErrorText**

# ErrorText

Explains why the last file or program function failed.

## Syntax

```c
String ErrorText(void)
```

## Return value

A sentence in the language of Windows, or an empty text after success.

## Example

```c
if (!FileCopy(L"a.txt", L"b.txt")) MsgBox(ErrorText(), vbCritical);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[MsgBox](msgbox.md)

---

← [AppPath](apppath.md) · [Shell](shell.md) →
