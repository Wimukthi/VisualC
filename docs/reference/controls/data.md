[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **Data**

# Data

Connects the form to a database table. Bind other controls to its columns and click it to see the next record.

![Data in a running program](../../images/control-data.png)

## Example

```c
if (!ui_db_save(form->data1)) MsgBox(ui_db_error(form->data1), vcExclamation);
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Source** | sqlite:file.db\|table opens a database table. Items separated by \| give a simple record list. |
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
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Change | `data1_change` | Runs after moving to another record. |
| Focus | `data1_focus` | The function that runs when the control gets the keyboard focus. The arrow writes it for you. |
| Leave | `data1_leave` | The function that runs when the focus moves away. A good place to check what was typed. |
| Double-click | `data1_double` | The function that runs on a double-click. |
| Enter | `data1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `data1_exit` | The function that runs when the mouse leaves the control. |
| Right | `data1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_db_new](../functions/ui_db_new.md)  Starts an empty record.
- [ui_db_save](../functions/ui_db_save.md)  Stores the bound controls in the current record.
- [ui_db_delete](../functions/ui_db_delete.md)  Deletes the current record.
- [ui_db_move](../functions/ui_db_move.md)  Moves to another record.
- [ui_db_error](../functions/ui_db_error.md)  Explains why the last database call failed.

## Facts

A new Data is 208 × 32 units large and is named `data1`, `data2` and so on.

---

← [Line](line.md) · [OLE](ole.md) →
