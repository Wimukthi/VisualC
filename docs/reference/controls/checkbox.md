[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **CheckBox**

# CheckBox

A yes or no choice. Each check box stands on its own.

![CheckBox in a running program](../../images/control-checkbox.png)

## Example

```c
if (ui_checked(form->check1)) ui_text(form->label1, L"With breakfast");
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Text** | The words beside the box. |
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
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Checked](../properties.md#checked) | Yes starts with the mark set. Read it with ui_checked and change it with ui_check. |
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Click | `check1_click` | Runs when the mark changes. |
| Focus | `check1_focus` | The function that runs when the control gets the keyboard focus. The arrow writes it for you. |
| Leave | `check1_leave` | The function that runs when the focus moves away. A good place to check what was typed. |
| Double-click | `check1_double` | The function that runs on a double-click. |
| Enter | `check1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `check1_exit` | The function that runs when the mouse leaves the control. |
| Right | `check1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_checked](../functions/ui_checked.md)  Reads a check box or radio button.
- [ui_check](../functions/ui_check.md)  Changes a check box or radio button.

## Facts

A new CheckBox is 144 × 28 units large and is named `check1`, `check2` and so on.

---

← [TextBox](textbox.md) · [Radio](radio.md) →
