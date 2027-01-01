[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_read**

# ui_read

Copies the text of a control into an array. TextOf does the same without an array.

## Syntax

```c
int ui_read(UiControl control, wchar_t *text, int size)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | The control to read. |
| `text` | An array that receives the text. |
| `size` | The room in the array, in characters. |

## Return value

The number of characters.

## Example

```c
wchar_t name[100];
ui_read(form->text1, name, 100);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[TextOf](textof.md)

---

← [ui_text](ui_text.md) · [ui_set_int](ui_set_int.md) →
