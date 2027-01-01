[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **Split**

# Split

Divides a text into parts.

## Syntax

```c
String *Split(String text, String separator[, int *count])
```

## Parameters

| Name | Meaning |
|---|---|
| `text` | The text to divide. |
| `separator` | The text between two parts. |
| `count` | Receives the number of parts. |

## Return value

The parts. The first one is number 0.

## Example

```c
int n;
String *parts = Split(L"red,green,blue", L",", &n);
for (int i = 0; i < n; i++) ui_add(form->list1, parts[i]);
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[Join](join.md)

---

← [Asc](asc.md) · [Join](join.md) →
