[Documentation](../../README.md) › [Reference](../../reference.md) › [Messages](../../reference.md#messages) › **InputBox**

# InputBox

Asks for one line of text. Call InputCancelled to tell Cancel from an empty answer.

## Syntax

```c
String InputBox(String prompt[, String title[, String start]])
```

## Parameters

| Name | Meaning |
|---|---|
| `prompt` | The question to show above the box. |
| `title` | The title of the window. Leave it out to use the title of your program. |
| `start` | The text in the box at the beginning. |

## Return value

The typed text, or an empty text after Cancel.

## Example

```c
String name = InputBox(L"What is your name?", L"Welcome");
if (Len(name)) ui_text(form->label1, Concat(L"Hello ", name));
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[InputCancelled](inputcancelled.md) · [MsgBox](msgbox.md)

---

← [MsgBox](msgbox.md) · [InputCancelled](inputcancelled.md) →
