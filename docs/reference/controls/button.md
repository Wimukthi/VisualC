[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **Button**

# Button

A button that runs your code when it is pressed.

![Button in a running program](../../images/control-button.png)

## Example

```c
ui_text(form->button1, L"Please wait");
ui_enable(form->button1, 0);
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Text** | The words on the button. An & underlines the letter after it. Write && to show an &. |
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
| [Align](../properties.md#align) | Where the text sits. Labels and buttons start centered, text boxes start at the left. Choices: Default, Left, Center, Right. |
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Picture](../properties.md#picture) | A small picture beside the words of the button, or alone when the button has no words. PNG, JPEG, GIF, BMP or ICO. It is stored inside your program. Change it while running with ui_picture. |
| [Default](../properties.md#default) | Yes lets the Enter key press this button from anywhere on the form. Use it for OK. |
| [Cancel](../properties.md#cancel) | Yes lets the Esc key press this button. Use it for Cancel or Close. |
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Click | `button1_click` | Runs when the button is pressed. |
| Focus | `button1_focus` | The function that runs when the control gets the keyboard focus. The arrow writes it for you. |
| Leave | `button1_leave` | The function that runs when the focus moves away. A good place to check what was typed. |
| Double-click | `button1_double` | The function that runs on a double-click. |
| Enter | `button1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `button1_exit` | The function that runs when the mouse leaves the control. |
| Right | `button1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_text](../functions/ui_text.md)  Changes the text of a control.
- [ui_enable](../functions/ui_enable.md)  Allows or blocks the use of a control.
- [ui_focus](../functions/ui_focus.md)  Moves the keyboard focus to a control.

## Facts

A new Button is 112 × 36 units large and is named `button1`, `button2` and so on.

---

[Label](label.md) →
