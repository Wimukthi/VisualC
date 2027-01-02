[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **StatusBar**

# StatusBar

A line at the bottom of the window for short messages. Change a part with ui_set_cell.

![StatusBar in a running program](../../images/control-statusbar.png)

## Example

```c
ui_set_cell(form->statusbar1, 0, 0, L"Saved");
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Parts** | The texts of the parts, separated by \|, for example Ready\|Line 1. The first part takes the free space. |
| [Left](../properties.md#left) | Distance from the left edge of the form. 96 units make one inch on every screen. |
| [Top](../properties.md#top) | Distance from the top edge of the form. |
| [Width](../properties.md#width) | How wide the control is. |
| [Height](../properties.md#height) | How tall the control is. |
| [Anchor](../properties.md#anchor) | What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place. |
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
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Click | `statusbar1_click` | Runs when a part is clicked. ui_index tells which one. |

## Useful functions

- [ui_set_cell](../functions/ui_set_cell.md)  Changes one cell of a table, one item of a list or one part of a status bar.
- [ui_text](../functions/ui_text.md)  Changes the text of a control.
- [ui_index](../functions/ui_index.md)  Tells which item is selected.

## Facts

A new StatusBar is 320 × 28 units large and is named `statusbar1`, `statusbar2` and so on.

---

← [LinkLabel](linklabel.md)
