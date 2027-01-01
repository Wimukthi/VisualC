[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **DeleteSetting**

# DeleteSetting

Forgets a value stored with SaveSetting.

## Syntax

```c
int DeleteSetting(String app, String section, String key)
```

## Parameters

| Name | Meaning |
|---|---|
| `app` | The name of your program. |
| `section` | A group of settings. |
| `key` | The name of the setting. |

## Return value

True when it worked.

## Example

```c
DeleteSetting(L"Notes", L"Window", L"Title");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[SaveSetting](savesetting.md) · [GetSetting](getsetting.md)

---

← [GetSetting](getsetting.md) · [DoEvents](doevents.md) →
