[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_picture**

# ui_picture

Shows another picture.

## Syntax

```c
int ui_picture(UiControl control, const wchar_t *path)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A PictureBox or Image. |
| `path` | A PNG, JPEG, GIF, BMP or TIFF file. |

## Return value

1 when the picture was loaded.

## Example

```c
ui_picture(form->picture1, L"cat.png");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ShowOpen](showopen.md)

---

← [ui_range](ui_range.md) · [ui_directory](ui_directory.md) →
