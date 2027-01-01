[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ui_open_file**

# ui_open_file

Shows the dialog for opening a file. ShowOpen does the same without an array.

## Syntax

```c
int ui_open_file(wchar_t *path, int size, const wchar_t *filter)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | An array that receives the path. |
| `size` | The room in the array, in characters. |
| `filter` | Pairs of a name and a pattern, separated by bars. |

## Return value

1 when a file was chosen, 0 after Cancel.

## Example

```c
wchar_t path[300];
if (ui_open_file(path, 300, L"Pictures|*.png;*.jpg")) ui_picture(form->picture1, path);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ShowOpen](showopen.md) · [ui_save_file](ui_save_file.md)

---

← [ui_ask](ui_ask.md) · [ui_save_file](ui_save_file.md) →
