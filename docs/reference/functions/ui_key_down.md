[Documentation](../../README.md) › [Reference](../../reference.md) › [Drawing and games](../../reference.md#drawing-and-games) › **ui_key_down**

# ui_key_down

Tells whether a key is held right now. Ask in a Timer to steer a game.

## Syntax

```c
int ui_key_down(int key)
```

## Parameters

| Name | Meaning |
|---|---|
| `key` | The Windows code of the key. 'A' to 'Z' and '0' to '9' are the characters, the arrows are 0x25 left, 0x26 up, 0x27 right and 0x28 down. |

## Return value

1 while the key is held, 0 otherwise.

## Example

```c
if (ui_key_down(0x25)) form->state.x -= 5;
```

## Requirements

Available in every form. Other source files need `#include "ui.h"`.

## See also

[ui_key](ui_key.md)

---

← [ui_mouse_down](ui_mouse_down.md) · [ItemOf](itemof.md) →
