[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **TextBox**

# TextBox

One line that people can type in. Read it with TextOf or ui_read.

![TextBox in a running program](../../images/control-textbox.png)

## Example

```c
if (!Len(Trim(TextOf(form->text1)))) {
    MsgBox(L"Please enter a name.", vcExclamation);
    ui_focus(form->text1);
}
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Text** | The text in the box when the form opens. Leave it empty for a blank box. |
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
| [Read only](../properties.md#read-only) | Yes shows text that can be selected and copied but not changed. |
| [Placeholder](../properties.md#placeholder) | Gray help text shown while the box is empty, for example Your name. |
| [Max length](../properties.md#max-length) | The largest number of characters that can be typed. Leave it empty for no limit. |
| [Password](../properties.md#password) | Yes shows dots in place of the typed characters. |
| [Digits only](../properties.md#digits-only) | Yes accepts only the digits 0 to 9 while typing. |
| [Case](../properties.md#case) | Changes letters to capitals or small letters while typing. Choices: Any, UPPER, lower. |
| [Select all](../properties.md#select-all) | Yes selects the whole text when the box gets the focus, ready to be replaced. |
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Change | `text1_change` | Runs after every change of the text. |
| Focus | `text1_focus` | The function that runs when the control gets the keyboard focus. The arrow writes it for you. |
| Leave | `text1_leave` | The function that runs when the focus moves away. A good place to check what was typed. |
| Enter | `text1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `text1_exit` | The function that runs when the mouse leaves the control. |
| Right | `text1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_text](../functions/ui_text.md)  Changes the text of a control.
- [ui_read](../functions/ui_read.md)  Copies the text of a control into an array.
- [TextOf](../functions/textof.md)  Reads the text of any control.
- [ui_focus](../functions/ui_focus.md)  Moves the keyboard focus to a control.

## Facts

A new TextBox is 160 × 30 units large and is named `text1`, `text2` and so on.

---

← [Label](label.md) · [CheckBox](checkbox.md) →
