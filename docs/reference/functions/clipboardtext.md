[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **ClipboardText**

# ClipboardText

Reads the clipboard.

## Syntax

```c
String ClipboardText(void)
```

## Return value

The text on the clipboard, or an empty text.

## Example

```c
ui_text(form->text1, ClipboardText());
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[SetClipboardText](setclipboardtext.md)

---

← [Environ](environ.md) · [SetClipboardText](setclipboardtext.md) →
