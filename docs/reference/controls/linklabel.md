[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **LinkLabel**

# LinkLabel

Underlined text that opens a web page or runs your code.

![LinkLabel in a running program](../../images/control-linklabel.png)

## Example

```c
Launch(L"https://www.wikipedia.org");
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Text** | The words of the link. |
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
| [Address](../properties.md#address) | The web page, mail address or file to open, for example https://example.com. Leave it empty when only your event should run. |
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Click | `link1_click` | Runs when the link is clicked. |
| Focus | `link1_focus` | The function that runs when the control gets the keyboard focus. The arrow writes it for you. |
| Leave | `link1_leave` | The function that runs when the focus moves away. A good place to check what was typed. |
| Enter | `link1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `link1_exit` | The function that runs when the mouse leaves the control. |
| Right | `link1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_text](../functions/ui_text.md)  Changes the text of a control.
- [ui_color](../functions/ui_color.md)  Changes the color of the text.
- [Launch](../functions/launch.md)  Opens something with the program Windows uses for it.

## Facts

A new LinkLabel is 152 × 28 units large and is named `link1`, `link2` and so on.

---

← [RichTextBox](richtextbox.md) · [StatusBar](statusbar.md) →
