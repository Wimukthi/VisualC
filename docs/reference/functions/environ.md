[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **Environ**

# Environ

Reads an environment variable.

## Syntax

```c
String Environ(String name)
```

## Parameters

| Name | Meaning |
|---|---|
| `name` | For example USERNAME or TEMP. |

## Return value

The value, or an empty text.

## Example

```c
ui_text(form->label1, Concat(L"Hello ", Environ(L"USERNAME")));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

---

← [Launch](launch.md) · [ClipboardText](clipboardtext.md) →
