[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **Timer**

# Timer

Runs your code at regular intervals. It is invisible in the finished program.

## Example

```c
void timer1_tick(Main *form)
{
    ui_text(form->label1, Format(Now(), L"hh:nn:ss"));
}
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **Interval** | The time between two ticks in milliseconds. 1000 is one second, 10 is the shortest. |
| [Left](../properties.md#left) | Distance from the left edge of the form. 96 units make one inch on every screen. |
| [Top](../properties.md#top) | Distance from the top edge of the form. |
| [Width](../properties.md#width) | How wide the control is. |
| [Height](../properties.md#height) | How tall the control is. |
| [Anchor](../properties.md#anchor) | What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place. |
| [Enabled](../properties.md#enabled) | No makes the control gray and ignores the mouse and keyboard. Change it while running with ui_enable. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Tick | `timer1_tick` | Runs again and again, once per interval. |

## Useful functions

- [ui_enable](../functions/ui_enable.md)  Allows or blocks the use of a control.
- [Now](../functions/now.md)  Returns the date and the time.
- [Format](../functions/format.md)  Writes a number or a date the way you want it.

## Facts

A new Timer is 96 × 32 units large and is named `timer1`, `timer2` and so on.

---

← [VScrollBar](vscrollbar.md) · [DriveListBox](drivelistbox.md) →
