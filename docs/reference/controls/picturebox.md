[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **PictureBox**

# PictureBox

A picture with a border.

![PictureBox in a running program](../../images/control-picturebox.png)

## Example

```c
ui_picture(form->picture1, L"photo.jpg");
ui_draw_circle(form->picture1, 60, 60, 24, 0xFFD040);
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Picture** | A PNG, JPEG, GIF, BMP or TIFF file. A relative path starts at the project folder. The picture is stored inside your program. |
| [Left](../properties.md#left) | Distance from the left edge of the form. 96 units make one inch on every screen. |
| [Top](../properties.md#top) | Distance from the top edge of the form. |
| [Width](../properties.md#width) | How wide the control is. |
| [Height](../properties.md#height) | How tall the control is. |
| [Anchor](../properties.md#anchor) | What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place. |
| [Enabled](../properties.md#enabled) | No makes the control gray and ignores the mouse and keyboard. Change it while running with ui_enable. |
| [Visible](../properties.md#visible) | No hides the control when the form opens. Show it later with ui_visible. |
| [Tooltip](../properties.md#tooltip) | A short help text that appears when the mouse rests on the control. |
| [Back color](../properties.md#back-color) | The color behind the text, or the fill of a Shape. Leave it empty to follow the theme. Change it while running with ui_back. |
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Size mode](../properties.md#size-mode) | Stretch fills the box. Fit keeps the proportions. Center and Top left keep the original size. Choices: Stretch, Fit, Center, Top left. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Click | `picture1_click` | Runs when the picture is clicked. |
| Double-click | `picture1_double` | The function that runs on a double-click. |
| Enter | `picture1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `picture1_exit` | The function that runs when the mouse leaves the control. |
| Right | `picture1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_picture](../functions/ui_picture.md)  Shows another picture.
- [ui_draw_clear](../functions/ui_draw_clear.md)  Fills the whole picture with one color.
- [ui_draw_line](../functions/ui_draw_line.md)  Draws a smooth line with round ends.
- [ui_draw_circle](../functions/ui_draw_circle.md)  Draws a filled circle.
- [ui_draw_box](../functions/ui_draw_box.md)  Draws a filled rectangle.
- [ui_draw_text](../functions/ui_draw_text.md)  Writes words into the picture.

## Facts

A new PictureBox is 152 × 112 units large and is named `picture1`, `picture2` and so on.

---

← [Frame](frame.md) · [Image](image.md) →
