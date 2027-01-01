[Documentation](../../README.md) › [Reference](../../reference.md) › [Files and folders](../../reference.md#files-and-folders) › **WriteText**

# WriteText

Writes a text file in one step.

## Syntax

```c
int WriteText(String path, String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | The file to write. An existing file is replaced. |
| `text` | The new contents. |

## Return value

True when it worked.

## Example

```c
if (!WriteText(L"notes.txt", TextOf(form->memo1))) MsgBox(ErrorText(), vbCritical);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ReadText](readtext.md) · [AppendText](appendtext.md)

---

← [ReadText](readtext.md) · [AppendText](appendtext.md) →
