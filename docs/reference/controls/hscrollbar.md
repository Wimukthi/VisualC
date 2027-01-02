[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **HScrollBar**

# HScrollBar

A horizontal slider for choosing a number. Read it with ui_value.

![HScrollBar in a running program](../../images/control-hscrollbar.png)

## Example

```c
ui_set_number(form->label1, ui_value(form->hscroll1));
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Value** | The position at the start. |
| [Left](../properties.md#left) | Distance from the left edge of the form. 96 units make one inch on every screen. |
| [Top](../properties.md#top) | Distance from the top edge of the form. |
| [Width](../properties.md#width) | How wide the control is. |
| [Height](../properties.md#height) | How tall the control is. |
| [Anchor](../properties.md#anchor) | What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place. |
| [Enabled](../properties.md#enabled) | No makes the control gray and ignores the mouse and keyboard. Change it while running with ui_enable. |
| [Visible](../properties.md#visible) | No hides the control when the form opens. Show it later with ui_visible. |
| [Tooltip](../properties.md#tooltip) | A short help text that appears when the mouse rests on the control. |
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Minimum](../properties.md#minimum) | The smallest value. Empty means 0. |
| [Maximum](../properties.md#maximum) | The largest value. Empty means 100. |
| [Small step](../properties.md#small-step) | How far the arrows and the arrow keys move the value. Empty means 1. |
| [Large step](../properties.md#large-step) | How far a click beside the thumb or the Page Up key moves the value. Empty means 10. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Change | `hscroll1_change` | Runs while the thumb moves. |

## Useful functions

- [ui_value](../functions/ui_value.md)  Reads a control that holds a number.
- [ui_position](../functions/ui_position.md)  Changes a control that holds a number.

## Facts

A new HScrollBar is 160 × 20 units large and is named `hscroll1`, `hscroll2` and so on.

---

← [Image](image.md) · [VScrollBar](vscrollbar.md) →
