[Documentation](../../README.md) › [Reference](../../reference.md) › [Working with controls](../../reference.md#working-with-controls) › **ui_rich_format**

# ui_rich_format

Changes the look of the selected text, or of the text typed next.

## Syntax

```c
int ui_rich_format(UiControl control, const wchar_t *format)
```

## Parameters

| Name | Meaning |
|---|---|
| `control` | A RichTextBox. |
| `format` | bold, italic, underline or strikeout turn a style on or off. size 24 and color #C02030 set a size and a color. left, center, right and bullets change the paragraph. plain removes everything. |

## Return value

1 when it worked.

## Example

```c
ui_rich_format(form->rich1, L"bold");
ui_rich_format(form->rich1, L"color #C02030");
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_rich_load](ui_rich_load.md) · [ui_rich_save](ui_rich_save.md)

---

← [ui_set_date](ui_set_date.md) · [ui_rich_load](ui_rich_load.md) →
