[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **ui_save_file**

# ui_save_file

Shows the dialog for saving a file. ShowSave does the same without an array.

## Syntax

```c
int ui_save_file(wchar_t *path, int size, const wchar_t *filter)
```

## Parameters

| Name | Meaning |
|---|---|
| `path` | An array with the suggested name. It receives the chosen path. |
| `size` | The room in the array, in characters. |
| `filter` | Pairs of a name and a pattern, separated by bars. |

## Return value

1 when a file was chosen, 0 after Cancel.

## Example

```c
wchar_t path[300] = L"notes.txt";
if (ui_save_file(path, 300, L"Text files|*.txt")) ui_text(form->label1, path);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ShowSave](showsave.md) · [ui_open_file](ui_open_file.md)

---

← [ui_open_file](ui_open_file.md) · [Text](text.md) →
