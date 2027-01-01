[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **ReadText**

# ReadText

Reads a text file in one step.

## Syntax

```c
String ReadText(String path)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | The file to read. |

## Return value

The whole text, or an empty text when reading fails. ErrorText tells why.

## Example

```c
ui_text(form->memo1, ReadText(L"notes.txt"));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[WriteText](writetext.md) · [AppendText](appendtext.md) · [ErrorText](errortext.md)

---

← [DateDiff](datediff.md) · [WriteText](writetext.md) →
