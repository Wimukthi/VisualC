[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **SaveSetting**

# SaveSetting

Remembers a value for the next start of your program.

## Syntax

```c
int SaveSetting(String app, String section, String key, String value)
```

## Parameters

| Name | Meaning |
|---|---|
| `app` | The name of your program. |
| `section` | A group of settings. |
| `key` | The name of the setting. |
| `value` | The text to remember. |

## Return value

True when it worked.

## Example

```c
SaveSetting(L"Notes", L"Window", L"Title", TextOf(form->text1));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[GetSetting](getsetting.md) · [DeleteSetting](deletesetting.md)

---

← [SetClipboardText](setclipboardtext.md) · [GetSetting](getsetting.md) →
