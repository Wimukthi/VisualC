[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_directory**

# ui_directory

Lists the contents of a folder.

## Syntax

```c
void ui_directory(UiControl control, const wchar_t *path, int folders)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A DirListBox or FileListBox. |
| `path` | The folder, or a pattern such as C:\\Photos\\*.jpg for files. |
| `folders` | 1 lists folders, 0 lists files. |

## Return value

None.

## Example

```c
ui_directory(form->files1, L"C:\\Photos\\*.jpg", 0);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ShowFolder](showfolder.md) · [Dir](dir.md)

---

← [ui_picture](ui_picture.md) · [ui_date](ui_date.md) →
