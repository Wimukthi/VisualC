[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **ActiveX**

# ActiveX

Shows a component made by another program. Talk to it with the ui_ax functions.

## Example

```c
ui_ax_set(form->activex1, L"Silent", L"1");
```

## Properties

| Property | Description |
|---|---|
| [Name](../properties.md#name) | The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores. |
| **ProgID** | The registered name or CLSID of a 64-bit ActiveX control. |
| [Left](../properties.md#left) | Distance from the left edge of the form. 96 units make one inch on every screen. |
| [Top](../properties.md#top) | Distance from the top edge of the form. |
| [Width](../properties.md#width) | How wide the control is. |
| [Height](../properties.md#height) | How tall the control is. |
| [Anchor](../properties.md#anchor) | What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place. |
| [Enabled](../properties.md#enabled) | No makes the control gray and ignores the mouse and keyboard. Change it while running with ui_enable. |
| [Visible](../properties.md#visible) | No hides the control when the form opens. Show it later with ui_visible. |
| [Tooltip](../properties.md#tooltip) | A short help text that appears when the mouse rests on the control. |
| [Cursor](../properties.md#cursor) | The mouse pointer shown over the control. Hand suits anything that can be clicked. Choices: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No. |
| [Tab stop](../properties.md#tab-stop) | No makes the Tab key skip this control. |
| [Tab index](../properties.md#tab-index) | The position in the Tab key order. 1 comes first. Controls without a number follow in design order. |
| [Tag](../properties.md#tag) | Any text you want to keep with the control. Read it with ui_tag. |

## Events

| Event | Function name | When it runs |
|---|---|---|
| Event | `activex1_event` | Runs when the component raises an event. |

## Useful functions

- [ui_ax_set](../functions/ui_ax_set.md)  Changes a property of an ActiveX component.
- [ui_ax_get](../functions/ui_ax_get.md)  Reads a property of an ActiveX component.
- [ui_ax_call](../functions/ui_ax_call.md)  Calls a method of an ActiveX component.
- [ui_ax_event](../functions/ui_ax_event.md)  Tells which event the component raised.

## Facts

A new ActiveX is 192 × 80 units large and is named `activex1`, `activex2` and so on.

---

← [OLE](ole.md) · [TabControl](tabcontrol.md) →
