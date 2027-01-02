[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **AppendText**

# AppendText

Adds text to the end of a file.

## Syntax

```c
int AppendText(String path, String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | The file to extend. A missing file is created. |
| `text` | The text to add. End it with vcCrLf to complete the line. |

## Return value

True when it worked.

## Example

```c
AppendText(L"log.txt", Concat(Format(Now(), L"General Date"), L" started", vcCrLf));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[WriteText](writetext.md)

---

← [WriteText](writetext.md) · [FileExists](fileexists.md) →
