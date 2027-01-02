[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **ListView**

# ListView

A table with headings. Add rows with ui_add and read a cell with CellOf.

![ListView in a running program](../../images/control-listview.png)

## Example

```c
int row = ui_add(form->listview1, L"Ann;31");
ui_set_cell(form->listview1, row, 1, L"32");
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Rows** | The rows, separated by \|. A semicolon separates the cells of a row, for example Ann;31\|Ben;28. |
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
| [Selected](../properties.md#selected) | The number of the item selected at the start. The first item is 1. |
| [Multi-select](../properties.md#multi-select) | Yes allows several selected items with Ctrl or Shift. Test each one with ui_selected. |
| [Columns](../properties.md#columns) | The headings with their widths, for example Name:180\|Size:80. Columns without a width share the rest. Leave it empty for a plain list. |
| [Sortable](../properties.md#sortable) | Yes sorts the rows when a heading is clicked. A second click turns the order around. |
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Change | `listview1_change` | Runs when another row is chosen. |
| Focus | `listview1_focus` | The function that runs when the control gets the keyboard focus. The arrow writes it for you. |
| Leave | `listview1_leave` | The function that runs when the focus moves away. A good place to check what was typed. |
| Double-click | `listview1_double` | The function that runs on a double-click. |
| Enter | `listview1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `listview1_exit` | The function that runs when the mouse leaves the control. |
| Right | `listview1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_add](../functions/ui_add.md)  Adds an item to a list.
- [ui_set_cell](../functions/ui_set_cell.md)  Changes one cell of a table, one item of a list or one part of a status bar.
- [CellOf](../functions/cellof.md)  Reads one cell of a table.
- [ui_index](../functions/ui_index.md)  Tells which item is selected.
- [ui_remove](../functions/ui_remove.md)  Removes one item from a list.
- [ui_clear](../functions/ui_clear.md)  Removes all items from a list.
- [ui_count](../functions/ui_count.md)  Counts the items of a list.

## Facts

A new ListView is 280 × 160 units large and is named `listview1`, `listview2` and so on.

---

← [Calendar](calendar.md) · [TreeView](treeview.md) →
