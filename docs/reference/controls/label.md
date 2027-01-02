[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **Label**

# Label

Text that people read but do not change. Use it for headings, captions and results.

![Label in a running program](../../images/control-label.png)

## Example

```c
ui_text(form->label1, L"Saved");
ui_color(form->label1, 0x197737);
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Text** | The words to show. |
| [Left](../properties.md#left) | Distance from the left edge of the form. 96 units make one inch on every screen. |
| [Top](../properties.md#top) | Distance from the top edge of the form. |
| [Width](../properties.md#width) | How wide the control is. |
| [Height](../properties.md#height) | How tall the control is. |
| [Anchor](../properties.md#anchor) | What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place. |
| [Binding](../properties.md#binding) | Shows one database column here, for example data1.name. Needs a Data control with an sqlite: source. |
| [Enabled](../properties.md#enabled) | No makes the control gray and ignores the mouse and keyboard. Change it while running with ui_enable. |
| [Visible](../properties.md#visible) | No hides the control when the form opens. Show it later with ui_visible. |
| [Tooltip](../properties.md#tooltip) | A short help text that appears when the mouse rests on the control. |
| [Font](../properties.md#font) | The typeface, for example Georgia. Leave it empty for Segoe UI. The ... button opens the font list. |
| [Font size](../properties.md#font-size) | Text height from 6 to 200. Leave it empty for the normal size, 16. |
| [Bold](../properties.md#bold) | Yes draws thicker letters. |
| [Italic](../properties.md#italic) | Yes draws slanted letters. |
| [Underline](../properties.md#underline) | Yes draws a line below the text. |
| [Strikeout](../properties.md#strikeout) | Yes draws a line through the text. |
| [Color](../properties.md#color) | The color of the text or the line, for example #C02030. Leave it empty to follow the light or dark theme. Change it while running with ui_color. |
| [Back color](../properties.md#back-color) | The color behind the text, or the fill of a Shape. Leave it empty to follow the theme. Change it while running with ui_back. |
| [Align](../properties.md#align) | Where the text sits. Labels and buttons start centered, text boxes start at the left. Choices: Default, Left, Center, Right. |
| [Border](../properties.md#border) | Draws or removes the thin line around the control. Choices: Default, None, Line. |
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Several lines](../properties.md#several-lines) | Yes starts at the top and moves long text to the next line. No keeps one line in the middle. |
| [Ellipsis](../properties.md#ellipsis) | Yes ends text that does not fit with three dots, so nobody takes half a word for the whole. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Click | `label1_click` | Runs when the label is clicked. |
| Double-click | `label1_double` | The function that runs on a double-click. |
| Enter | `label1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `label1_exit` | The function that runs when the mouse leaves the control. |
| Right | `label1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_text](../functions/ui_text.md)  Changes the text of a control.
- [ui_set_number](../functions/ui_set_number.md)  Shows a whole number without a sign.
- [ui_color](../functions/ui_color.md)  Changes the color of the text.
- [ui_back](../functions/ui_back.md)  Changes the color behind the text.

## Facts

A new Label is 112 × 28 units large and is named `label1`, `label2` and so on.

---

← [Button](button.md) · [TextBox](textbox.md) →
