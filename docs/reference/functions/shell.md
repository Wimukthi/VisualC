[Documentation](../../README.md) › [Reference](../../reference.md) › [Programs and settings](../../reference.md#programs-and-settings) › **Shell**

# Shell

Starts another program and continues at once.

## Syntax

```c
int Shell(String command)
```

## Parameters

| Name | Meaning |
|---|---|
| `command` | The program and its options. |

## Return value

The process number, or 0 when it failed.

## Example

```c
Shell(L"notepad.exe notes.txt");
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Launch](launch.md)

---

← [ErrorText](errortext.md) · [Launch](launch.md) →
