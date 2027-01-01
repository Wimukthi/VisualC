[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **Launch**

# Launch

Opens something with the program Windows uses for it.

## Syntax

```c
int Launch(String target)
```

## Parameters

| Name | Meaning |
|---|---|
| `target` | A document, a folder or a web address. |

## Return value

True when it worked.

## Example

```c
Launch(L"https://www.example.com");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Shell](shell.md)

---

← [Shell](shell.md) · [Environ](environ.md) →
