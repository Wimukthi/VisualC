[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_rich_save**

# ui_rich_save

Writes the text of a RichTextBox to a file.

## Syntax

```c
int ui_rich_save(UiControl control, const wchar_t *path)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A RichTextBox. |
| `path` | The file to write. A name that ends in .rtf keeps the styles, any other name stores plain text. |

## Return value

1 when it worked.

## Example

```c
if (!ui_rich_save(form->rich1, L"letter.rtf")) MsgBox(L"The file could not be saved.");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_rich_load](ui_rich_load.md) · [ShowSave](showsave.md)

---

← [ui_rich_load](ui_rich_load.md) · [ui_draw_clear](ui_draw_clear.md) →
