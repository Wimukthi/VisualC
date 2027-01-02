[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_rich_load**

# ui_rich_load

Opens a file in a RichTextBox.

## Syntax

```c
int ui_rich_load(UiControl control, const wchar_t *path)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A RichTextBox. |
| `path` | An RTF file or a plain text file. |

## Return value

1 when it worked.

## Example

```c
String file = ShowOpen(L"Rich text|*.rtf|Text|*.txt");
if (Len(file)) ui_rich_load(form->rich1, file);
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_rich_save](ui_rich_save.md) · [ShowOpen](showopen.md)

---

← [ui_rich_format](ui_rich_format.md) · [ui_rich_save](ui_rich_save.md) →
