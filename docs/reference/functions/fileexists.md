[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **FileExists**

# FileExists

Checks for a file.

## Syntax

```c
int FileExists(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | The file to look for. |

## Return value

True when the file exists.

## Example

```c
if (FileExists(L"notes.txt")) ui_text(form->memo1, ReadText(L"notes.txt"));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[FolderExists](folderexists.md) · [Dir](dir.md)

---

← [AppendText](appendtext.md) · [FolderExists](folderexists.md) →
