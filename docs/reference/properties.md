[Documentation](../README.md) › [Reference](../reference.md) › **Properties**

# Properties

Select a control and change these values in the Properties window. The same explanation appears there below the list.

![The Properties window](../images/properties.png)

## Name

The name your C code uses for this control, for example form->button1. Use lowercase letters, digits and underscores.

## Text

The words shown on the control.

## Left

Distance from the left edge of the form. 96 units make one inch on every screen.

## Top

Distance from the top edge of the form.

## Width

How wide the control is.

## Height

How tall the control is.

## Anchor

What happens when the window is resized. x stretches the width, y the height, r follows the right edge, b follows the bottom edge. Combine them, for example xy. A dash keeps the control in place.

## Event

The C function that runs for the main event of this control. Click to write it.

## Binding

Shows one database column here, for example data1.name. Needs a Data control with an sqlite: source.

## Enabled

No makes the control gray and ignores the mouse and keyboard. Change it while running with ui_enable.

- **Value**: Yes or No
- **Found on**: every control

## Visible

No hides the control when the form opens. Show it later with ui_visible.

- **Value**: Yes or No
- **Found on**: every control except Timer

## Tooltip

A short help text that appears when the mouse rests on the control.

- **Value**: Text
- **Found on**: every control except Timer

## Font

The typeface, for example Georgia. Leave it empty for Segoe UI. The ... button opens the font list.

- **Value**: A font name
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md)

## Font size

Text height from 6 to 200. Leave it empty for the normal size, 16.

- **Value**: A number
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md)

## Bold

Yes draws thicker letters.

- **Value**: Yes or No
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md)

## Italic

Yes draws slanted letters.

- **Value**: Yes or No
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md)

## Underline

Yes draws a line below the text.

- **Value**: Yes or No
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md)

## Strikeout

Yes draws a line through the text.

- **Value**: Yes or No
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md)

## Color

The color of the text or the line, for example #C02030. Leave it empty to follow the light or dark theme. Change it while running with ui_color.

- **Value**: A color such as `#1A68D5`
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, OLE, ActiveX

## Back color

The color behind the text, or the fill of a Shape. Leave it empty to follow the theme. Change it while running with ui_back.

- **Value**: A color such as `#1A68D5`
- **Found on**: every control except Frame, HScrollBar, VScrollBar, Timer, Line, OLE, ActiveX

## Align

Where the text sits. Labels and buttons start centered, text boxes start at the left.

- **Value**: Default, Left, Center, Right
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md)

## Border

Draws or removes the thin line around the control.

- **Value**: Default, None, Line
- **Found on**: [Label](controls/label.md), [TextBox](controls/textbox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md)

## Cursor

The mouse pointer shown over the control. Hand suits anything that can be clicked.

- **Value**: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No
- **Found on**: every control except Timer

## Default

Yes lets the Enter key press this button from anywhere on the form. Use it for OK.

- **Value**: Yes or No
- **Found on**: [Button](controls/button.md)

## Cancel

Yes lets the Esc key press this button. Use it for Cancel or Close.

- **Value**: Yes or No
- **Found on**: [Button](controls/button.md)

## Checked

Yes starts with the mark set. Read it with ui_checked and change it with ui_check.

- **Value**: Yes or No
- **Found on**: [CheckBox](controls/checkbox.md), [Radio](controls/radio.md)

## Read only

Yes shows text that can be selected and copied but not changed.

- **Value**: Yes or No
- **Found on**: [TextBox](controls/textbox.md), [Multiline](controls/edit.md), [OLE](controls/ole.md)

## Placeholder

Gray help text shown while the box is empty, for example Your name.

- **Value**: Text
- **Found on**: [TextBox](controls/textbox.md), [ComboBox](controls/combobox.md)

## Max length

The largest number of characters that can be typed. Leave it empty for no limit.

- **Value**: A number
- **Found on**: [TextBox](controls/textbox.md), [ComboBox](controls/combobox.md), [Multiline](controls/edit.md)

## Password

Yes shows dots in place of the typed characters.

- **Value**: Yes or No
- **Found on**: [TextBox](controls/textbox.md)

## Digits only

Yes accepts only the digits 0 to 9 while typing.

- **Value**: Yes or No
- **Found on**: [TextBox](controls/textbox.md)

## Case

Changes letters to capitals or small letters while typing.

- **Value**: Any, UPPER, lower
- **Found on**: [TextBox](controls/textbox.md)

## Select all

Yes selects the whole text when the box gets the focus, ready to be replaced.

- **Value**: Yes or No
- **Found on**: [TextBox](controls/textbox.md)

## Word wrap

Yes moves long lines to the next row. No scrolls sideways.

- **Value**: Yes or No
- **Found on**: [Multiline](controls/edit.md)

## Scroll bars

Which scroll bars the multiline box shows.

- **Value**: Both, Vertical, None
- **Found on**: [Multiline](controls/edit.md)

## Sorted

Yes keeps the items in alphabetical order, including those added with ui_add.

- **Value**: Yes or No
- **Found on**: [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md)

## Selected

The number of the item selected at the start. The first item is 1.

- **Value**: A number
- **Found on**: [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md)

## Multi-select

Yes allows several selected items with Ctrl or Shift. Test each one with ui_selected.

- **Value**: Yes or No
- **Found on**: [ListBox](controls/listbox.md), [FileListBox](controls/filelistbox.md)

## Editable

Yes lets people type their own text as well as choose from the list.

- **Value**: Yes or No
- **Found on**: [ComboBox](controls/combobox.md)

## Drop rows

How many items the open list shows before it scrolls.

- **Value**: A number
- **Found on**: [ComboBox](controls/combobox.md), [DriveListBox](controls/drivelistbox.md)

## Minimum

The value at the left or top end. Empty means 0.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md)

## Maximum

The value at the right or bottom end. Empty means 100.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md)

## Small step

How far the arrows move the value. Empty means 1.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md)

## Large step

How far a click beside the thumb moves the value. Empty means 10.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md)

## Size mode

Stretch fills the box. Fit keeps the proportions. Center and Top left keep the original size.

- **Value**: Stretch, Fit, Center, Top left
- **Found on**: [PictureBox](controls/picturebox.md), [Image](controls/image.md)

## Line width

The thickness of the line, from 1 to 20.

- **Value**: A number
- **Found on**: [Shape](controls/shape.md), [Line](controls/line.md)

## Direction

Down runs from the top left corner to the bottom right one. Up runs from the bottom left to the top right.

- **Value**: Down, Up, Horizontal, Vertical
- **Found on**: [Line](controls/line.md)

## Tab stop

No makes the Tab key skip this control.

- **Value**: Yes or No
- **Found on**: every control except Label, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line

## Tab index

The position in the Tab key order. 1 comes first. Controls without a number follow in design order.

- **Value**: A number
- **Found on**: every control except Label, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line

## Tag

Any text you want to keep with the control. Read it with ui_tag.

- **Value**: Text
- **Found on**: every control

## On focus

The function that runs when the control gets the keyboard focus. The arrow writes it for you.

- **Value**: The name of a C function
- **Found on**: [Button](controls/button.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md), [OLE](controls/ole.md)

## On leave

The function that runs when the focus moves away. A good place to check what was typed.

- **Value**: The name of a C function
- **Found on**: [Button](controls/button.md), [TextBox](controls/textbox.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Data](controls/data.md), [OLE](controls/ole.md)

## On double

The function that runs on a double-click.

- **Value**: The name of a C function
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [CheckBox](controls/checkbox.md), [Radio](controls/radio.md), [ListBox](controls/listbox.md), [PictureBox](controls/picturebox.md), [Image](controls/image.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md), [Shape](controls/shape.md), [Line](controls/line.md), [Data](controls/data.md)

## Properties of the form

Click an empty place on the form to see these.

| Property | Description |
|---|---|
| **Font** | The typeface for every control without its own. Leave it empty for Segoe UI. |
| **Font size** | The text height for every control without its own. Leave it empty for 16. |
| **Back color** | The color of the form. Leave it empty to follow the light or dark theme. |
| **Fixed size** | Yes prevents people from resizing the window. |
| **Maximized** | Yes opens the window across the whole screen. |
| **On top** | Yes keeps the window in front of all others. |
| **Minimize box** | No removes the minimize button from the title bar. |
| **Maximize box** | No disables the maximize button in the title bar. |
| **Opacity** | How solid the window is, from 20 to 100 percent. Empty means solid. |
| **On load** | The function that runs once, before the form appears. Set starting values here. |
| **On close** | The function that runs when the window is about to close. Call ui_cancel in it to keep the window open. |
| **On resize** | The function that runs after the window changes its size. |
| **On key** | The function that sees every key before the controls do. Read the key with ui_key. |
