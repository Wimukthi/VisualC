[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **TreeView**

# TreeView

Items below other items that can be opened and closed, like folders.

![TreeView in a running program](../../images/control-treeview.png)

## Example

```c
int fruit = ui_add(form->tree1, L"Fruit");
ui_add_child(form->tree1, fruit, L"Apple");
ui_expand(form->tree1, fruit, 1);
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Items** | The items, separated by \|. Each > in front moves an item one level down, for example Fruit\|>Apple\|>Pear. |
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
| [Expanded](../properties.md#expanded) | Yes opens all branches at the start. |
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Change | `tree1_change` | Runs when another item is chosen. |
| Focus | `tree1_focus` | The function that runs when the control gets the keyboard focus. The arrow writes it for you. |
| Leave | `tree1_leave` | The function that runs when the focus moves away. A good place to check what was typed. |
| Double-click | `tree1_double` | The function that runs on a double-click. |
| Enter | `tree1_enter` | The function that runs when the mouse moves onto the control. |
| Exit | `tree1_exit` | The function that runs when the mouse leaves the control. |
| Right | `tree1_right` | The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu. |

## Useful functions

- [ui_add](../functions/ui_add.md)  Adds an item to a list.
- [ui_add_child](../functions/ui_add_child.md)  Adds an item below another item of a tree.
- [ui_expand](../functions/ui_expand.md)  Opens or closes a branch of a tree.
- [ui_index](../functions/ui_index.md)  Tells which item is selected.
- [ItemOf](../functions/itemof.md)  Reads one item of a list.
- [ui_remove](../functions/ui_remove.md)  Removes one item from a list.
- [ui_clear](../functions/ui_clear.md)  Removes all items from a list.

## Facts

A new TreeView is 200 × 160 units large and is named `tree1`, `tree2` and so on.

---

← [ListView](listview.md) · [RichTextBox](richtextbox.md) →
