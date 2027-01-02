[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **Shape**

# Shape

A drawn ellipse or rectangle for decoration. Back color fills it.

![Shape in a running program](../../images/control-shape.png)

## Example

```c
ui_back(form->shape1, 0x197737);
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Shape** | Ellipse, Rectangle or Rounded. |
| [Left](../properties.md#left) | Distance from the left edge of the form. 96 units make one inch on every screen. |
| [Top](../properties.md#top) | Distance from the top edge of the form. |
| [Width](../properties.md#width) | How wide the control is. |
| [Height](../properties.md#height) | How tall the control is. |
| [Anchor](../properties.md#anchor) | What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place. |
| [Enabled](../properties.md#enabled) | No makes the control gray and ignores the mouse and keyboard. Change it while running with ui_enable. |
| [Visible](../properties.md#visible) | No hides the control when the form opens. Show it later with ui_visible. |
| [Tooltip](../properties.md#tooltip) | A short help text that appears when the mouse rests on the control. |
| [Color](../properties.md#color) | The color of the text or the line, for example #C02030. Leave it empty to follow the light or dark theme. Change it while running with ui_color. |
| [Back color](../properties.md#back-color) | The color behind the text, or the fill of a Shape. Leave it empty to follow the theme. Change it while running with ui_back. |
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Line width](../properties.md#line-width) | The thickness of the line, from 1 to 20. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Click | `shape1_click` | Runs when the shape is clicked. |
| Double-click | `shape1_double` | The function that runs on a double-click. |
| Enter | `shape1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `shape1_exit` | The function that runs when the mouse leaves the control. |
| Right | `shape1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_back](../functions/ui_back.md)  Changes the color behind the text.
- [ui_color](../functions/ui_color.md)  Changes the color of the text.
- [ui_visible](../functions/ui_visible.md)  Shows or hides a control.

## Facts

A new Shape is 112 × 80 units large and is named `shape1`, `shape2` and so on.

---

← [FileListBox](filelistbox.md) · [Line](line.md) →
