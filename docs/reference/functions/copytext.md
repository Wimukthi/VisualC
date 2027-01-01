[Documentation](../../README.md) › [Reference](../../reference.md) › [Text](../../reference.md#text) › **CopyText**

# CopyText

Stores a text in an array. Results of the other functions are temporary and vanish after the event handler returns, so copy what you want to keep. A long text is shortened to fit.

## Syntax

```c
int CopyText(target, String text)
```

## Parameters

| Name | Meaning |
|---|---|
| `target` | An array of wchar_t, for example form->state.name. |
| `text` | The text to keep. |

## Return value

True when the whole text fits.

## Example

```c
CopyText(form->state.name, TextOf(form->text1));
```

## Requirements

Needs `#include "vb.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[TextOf](textof.md)

---

← [Join](join.md) · [Format](format.md) →
