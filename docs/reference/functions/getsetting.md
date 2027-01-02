[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **GetSetting**

# GetSetting

Reads a value stored with SaveSetting.

## Syntax

```c
String GetSetting(String app, String section, String key[, String missing])
```

## Parameters

| Name | Meaning |
|---|---|
| `app` | The name of your program. |
| `section` | A group of settings. |
| `key` | The name of the setting. |
| `missing` | The text to return when nothing was saved yet. |

## Return value

The remembered text.

## Example

```c
ui_text(form->text1, GetSetting(L"Notes", L"Window", L"Title", L"Untitled"));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[SaveSetting](savesetting.md)

---

← [SaveSetting](savesetting.md) · [DeleteSetting](deletesetting.md) →
