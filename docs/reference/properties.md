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
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, OLE, ActiveX

## Font size

Text height from 6 to 200. Leave it empty for the normal size, 16.

- **Value**: A number
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, OLE, ActiveX

## Bold

Yes draws thicker letters.

- **Value**: Yes or No
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, OLE, ActiveX

## Italic

Yes draws slanted letters.

- **Value**: Yes or No
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, OLE, ActiveX

## Underline

Yes draws a line below the text.

- **Value**: Yes or No
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, OLE, ActiveX

## Strikeout

Yes draws a line through the text.

- **Value**: Yes or No
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, OLE, ActiveX

## Color

The color of the text or the line, for example #C02030. Leave it empty to follow the light or dark theme. Change it while running with ui_color.

- **Value**: A color such as `#1A68D5`
- **Found on**: every control except Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, OLE, ActiveX, RichTextBox

## Back color

The color behind the text, or the fill of a Shape. Leave it empty to follow the theme. Change it while running with ui_back.

- **Value**: A color such as `#1A68D5`
- **Found on**: every control except Frame, HScrollBar, VScrollBar, Timer, Line, OLE, ActiveX, RichTextBox

## Align

Where the text sits. Labels and buttons start centered, text boxes start at the left.

- **Value**: Default, Left, Center, Right
- **Found on**: [Button](controls/button.md), [Label](controls/label.md), [TextBox](controls/textbox.md), [NumberBox](controls/numberbox.md), [LinkLabel](controls/linklabel.md)

## Border

Draws or removes the thin line around the control.

- **Value**: Default, None, Line
- **Found on**: [Label](controls/label.md), [TextBox](controls/textbox.md), [ListBox](controls/listbox.md), [Multiline](controls/edit.md)

## Cursor

The mouse pointer shown over the control. Hand suits anything that can be clicked.

- **Value**: Default, Arrow, Hand, Cross, Text, Wait, Help, Move, No
- **Found on**: every control except Timer

## Picture

A small picture beside the words of the button, or alone when the button has no words. PNG, JPEG, GIF, BMP or ICO. It is stored inside your program. Change it while running with ui_picture.

- **Value**: A picture file
- **Found on**: [Button](controls/button.md)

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
- **Found on**: [TextBox](controls/textbox.md), [Multiline](controls/edit.md), [OLE](controls/ole.md), [RichTextBox](controls/richtextbox.md)

## Placeholder

Gray help text shown while the box is empty, for example Your name.

- **Value**: Text
- **Found on**: [TextBox](controls/textbox.md), [ComboBox](controls/combobox.md), [DatePicker](controls/datepicker.md)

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

## Several lines

Yes starts at the top and moves long text to the next line. No keeps one line in the middle.

- **Value**: Yes or No
- **Found on**: [Label](controls/label.md)

## Ellipsis

Yes ends text that does not fit with three dots, so nobody takes half a word for the whole.

- **Value**: Yes or No
- **Found on**: [Label](controls/label.md)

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
- **Found on**: [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [TabControl](controls/tabcontrol.md), [ListView](controls/listview.md), [TreeView](controls/treeview.md)

## Multi-select

Yes allows several selected items with Ctrl or Shift. Test each one with ui_selected.

- **Value**: Yes or No
- **Found on**: [ListBox](controls/listbox.md), [FileListBox](controls/filelistbox.md), [ListView](controls/listview.md)

## Columns

The headings with their widths, for example Name:180|Size:80. Columns without a width share the rest. Leave it empty for a plain list.

- **Value**: Text
- **Found on**: [ListView](controls/listview.md)

## Sortable

Yes sorts the rows when a heading is clicked. A second click turns the order around.

- **Value**: Yes or No
- **Found on**: [ListView](controls/listview.md)

## Expanded

Yes opens all branches at the start.

- **Value**: Yes or No
- **Found on**: [TreeView](controls/treeview.md)

## Icons

Yes shows the picture Windows uses for each drive, folder or kind of file.

- **Value**: Yes or No
- **Found on**: [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md)

## Row height

The height of one item, from 12 to 200. Leave it empty to fit the font. Larger rows are easier to hit with a finger.

- **Value**: A number
- **Found on**: [ComboBox](controls/combobox.md), [ListBox](controls/listbox.md), [DriveListBox](controls/drivelistbox.md), [DirListBox](controls/dirlistbox.md), [FileListBox](controls/filelistbox.md)

## Editable

Yes lets people type their own text as well as choose from the list.

- **Value**: Yes or No
- **Found on**: [ComboBox](controls/combobox.md)

## Drop rows

How many items the open list shows before it scrolls.

- **Value**: A number
- **Found on**: [ComboBox](controls/combobox.md), [DriveListBox](controls/drivelistbox.md)

## Minimum

The smallest value. Empty means 0.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md), [ProgressBar](controls/progressbar.md), [Slider](controls/slider.md), [NumberBox](controls/numberbox.md)

## Maximum

The largest value. Empty means 100.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md), [ProgressBar](controls/progressbar.md), [Slider](controls/slider.md), [NumberBox](controls/numberbox.md)

## Small step

How far the arrows and the arrow keys move the value. Empty means 1.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md), [Slider](controls/slider.md), [NumberBox](controls/numberbox.md)

## Large step

How far a click beside the thumb or the Page Up key moves the value. Empty means 10.

- **Value**: A number
- **Found on**: [HScrollBar](controls/hscrollbar.md), [VScrollBar](controls/vscrollbar.md), [Slider](controls/slider.md), [NumberBox](controls/numberbox.md)

## Show value

Yes writes the value beside the slider, or the percentage on the progress bar.

- **Value**: Yes or No
- **Found on**: [ProgressBar](controls/progressbar.md), [Slider](controls/slider.md)

## Busy

Yes moves the bar all the time. Use it while nobody knows how long the work takes.

- **Value**: Yes or No
- **Found on**: [ProgressBar](controls/progressbar.md)

## Address

The web page, mail address or file to open, for example https://example.com. Leave it empty when only your event should run.

- **Value**: Text
- **Found on**: [LinkLabel](controls/linklabel.md)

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
- **Found on**: every control except Label, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, ProgressBar, StatusBar

## Tab index

The position in the Tab key order. 1 comes first. Controls without a number follow in design order.

- **Value**: A number
- **Found on**: every control except Label, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, TabControl, ProgressBar, StatusBar

## Tag

Any text you want to keep with the control. Read it with ui_tag.

- **Value**: Text
- **Found on**: every control

## On focus

The function that runs when the control gets the keyboard focus. The arrow writes it for you.

- **Value**: The name of a C function
- **Found on**: every control except Label, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, ActiveX, ProgressBar, StatusBar

## On leave

The function that runs when the focus moves away. A good place to check what was typed.

- **Value**: The name of a C function
- **Found on**: every control except Label, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, Shape, Line, ActiveX, ProgressBar, StatusBar

## On double

The function that runs on a double-click.

- **Value**: The name of a C function
- **Found on**: every control except TextBox, ComboBox, Multiline, Frame, HScrollBar, VScrollBar, Timer, DriveListBox, OLE, ActiveX, TabControl, ProgressBar, Slider, NumberBox, DatePicker, Calendar, RichTextBox, LinkLabel, StatusBar

## On enter

The function that runs when the mouse moves onto the control.

- **Value**: The name of a C function
- **Found on**: every control except Frame, HScrollBar, VScrollBar, Timer, OLE, ActiveX, StatusBar

## On exit

The function that runs when the mouse leaves the control.

- **Value**: The name of a C function
- **Found on**: every control except Frame, HScrollBar, VScrollBar, Timer, OLE, ActiveX, StatusBar

## On right

The function that runs on a right-click, or when the menu key is pressed. Show a menu there with PopupMenu.

- **Value**: The name of a C function
- **Found on**: every control except Frame, HScrollBar, VScrollBar, Timer, OLE, ActiveX, StatusBar

## Properties of the form

Click an empty place on the form to see these.

| Property | Description |
|---|---|
| **Icon** | The picture in the title bar and the taskbar. The icon of the first form is also the icon of your program file. Choose an ICO, PNG, JPEG or BMP file. VisualC makes all the sizes Windows needs. |
| **Font** | The typeface for every control without its own. Leave it empty for Segoe UI. |
| **Font size** | The text height for every control without its own. Leave it empty for 16. |
| **Back color** | The color of the form. Leave it empty to follow the light or dark theme. |
| **Text color** | The color of the text on every control without its own. Leave it empty to follow the theme. |
| **Fixed size** | Yes prevents people from resizing the window. |
| **Minimum width** | The narrowest the window can get, without its border. Leave it empty to stop at the designed width. |
| **Minimum height** | The lowest the window can get, without its border. Leave it empty to stop at the designed height. |
| **Maximum width** | The widest the window can get. Leave it empty for no limit. |
| **Maximum height** | The tallest the window can get. Leave it empty for no limit. |
| **Maximized** | Yes opens the window across the whole screen. |
| **On top** | Yes keeps the window in front of all others. |
| **Minimize box** | No removes the minimize button from the title bar. |
| **Maximize box** | No disables the maximize button in the title bar. |
| **Close box** | No turns off the close button and Alt+F4. Give people another way out, for example a button that calls ui_close. |
| **Title bar** | No removes the title bar and the border, for a splash screen or a small tool. Drag an empty spot of the form to move it. |
| **In taskbar** | No keeps the window out of the taskbar. |
| **Opacity** | How solid the window is, from 20 to 100 percent. Empty means solid. |
| **On load** | The function that runs once, before the form appears. Set starting values here. |
| **On close** | The function that runs when the window is about to close. Call ui_cancel in it to keep the window open. |
| **On resize** | The function that runs after the window changes its size. |
| **On key** | The function that sees every key before the controls do. Read the key with ui_key. |
