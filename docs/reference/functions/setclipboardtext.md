[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **SetClipboardText**

# SetClipboardText

Puts text on the clipboard.

## Syntax

```c
int SetClipboardText(String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | The text to copy. |

## Return value

True when it worked.

## Example

```c
SetClipboardText(TextOf(form->text1));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[ClipboardText](clipboardtext.md)

---

← [ClipboardText](clipboardtext.md) · [SaveSetting](savesetting.md) →
