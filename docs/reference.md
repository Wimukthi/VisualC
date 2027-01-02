[Documentation](README.md) › **Reference**

# Reference

VisualC 0.4.0 has 33 controls and 164 built-in functions. Each has a page with its syntax, its parameters and an example.

- [Controls](#controls)
- [Properties](reference/properties.md)
- [Messages](#messages)  Show a message, ask a question or let people choose a file.
- [Text](#text)  Join, cut, search and change texts.
- [Numbers](#numbers)  Calculate, round and turn text into numbers.
- [Dates and times](#dates-and-times)  Read the clock and calculate with dates.
- [Files and folders](#files-and-folders)  Read, write, copy and find files.
- [Programs and settings](#programs-and-settings)  Start programs, remember settings and ask Windows.
- [Working with controls](#working-with-controls)  Read and change the controls on a form.
- [Drawing and games](#drawing-and-games)  Draw on a PictureBox and ask for the mouse and the keys.
- [Lists](#lists)  Fill list boxes and read the choice.
- [Forms](#forms)  Open, close and control windows.
- [Database](#database)  Work with the records of a Data control.
- [ActiveX](#activex)  Talk to components made by others.
- [Constants](reference/constants.md)
- [Menus and shortcuts](reference/commands.md)

## Controls

![Every visible control in a running program](images/gallery.png)

![The newer controls](images/gallery2.png)

| Control | Description | Main event |
|---|---|---|
| [Button](reference/controls/button.md) | A button that runs your code when it is pressed. | Click |
| [Label](reference/controls/label.md) | Text that people read but do not change. Use it for headings, captions and results. | Click |
| [TextBox](reference/controls/textbox.md) | One line that people can type in. Read it with TextOf or ui_read. | Change |
| [CheckBox](reference/controls/checkbox.md) | A yes or no choice. Each check box stands on its own. | Click |
| [Radio](reference/controls/radio.md) | One choice out of several. Radio buttons placed one after another form a group, and only one of them stays selected. | Click |
| [ComboBox](reference/controls/combobox.md) | A drop-down list that saves space. Only the chosen item stays visible. | Change |
| [ListBox](reference/controls/listbox.md) | A list with several visible items. | Change |
| [Multiline](reference/controls/edit.md) | A text box with many lines, for notes and longer text. The toolbox calls it Multiline. | Change |
| [Frame](reference/controls/frame.md) | A titled border that shows which controls belong together. |  |
| [PictureBox](reference/controls/picturebox.md) | A picture with a border. | Click |
| [Image](reference/controls/image.md) | A picture without a border, for logos and icons. Transparent areas show the form. | Click |
| [HScrollBar](reference/controls/hscrollbar.md) | A horizontal slider for choosing a number. Read it with ui_value. | Change |
| [VScrollBar](reference/controls/vscrollbar.md) | A vertical slider for choosing a number. Read it with ui_value. | Change |
| [Timer](reference/controls/timer.md) | Runs your code at regular intervals. It is invisible in the finished program. | Tick |
| [DriveListBox](reference/controls/drivelistbox.md) | A drop-down list of the drives on this computer. | Change |
| [DirListBox](reference/controls/dirlistbox.md) | A list of the folders inside a folder. Change it with ui_directory. | Change |
| [FileListBox](reference/controls/filelistbox.md) | A list of files that match a pattern. Change it with ui_directory. | Change |
| [Shape](reference/controls/shape.md) | A drawn ellipse or rectangle for decoration. Back color fills it. | Click |
| [Line](reference/controls/line.md) | A straight line that separates parts of a form. | Click |
| [Data](reference/controls/data.md) | Connects the form to a database table. Bind other controls to its columns and click it to see the next record. | Change |
| [OLE](reference/controls/ole.md) | A rich text area. Paste formatted text, pictures or objects into it while the program runs. | Change |
| [ActiveX](reference/controls/activex.md) | Shows a component made by another program. Talk to it with the ui_ax functions. | Event |
| [TabControl](reference/controls/tabcontrol.md) | Several pages in the space of one. Click a tab in the designer and drop controls on its page. Nothing needs to be written to change pages. | Change |
| [ProgressBar](reference/controls/progressbar.md) | Shows how much of a long job is done. Move it with ui_position. | Click |
| [Slider](reference/controls/slider.md) | A knob on a line for choosing a number quickly. It stands upright when it is taller than wide. Read it with ui_value. | Change |
| [NumberBox](reference/controls/numberbox.md) | A box for a whole number with two arrows. It accepts only digits and keeps the number between Minimum and Maximum. Read it with ui_value. | Change |
| [DatePicker](reference/controls/datepicker.md) | One date that opens a calendar. Dates appear in the style of the computer. Read it with ui_date. | Change |
| [Calendar](reference/controls/calendar.md) | A whole month to choose a date from. Read it with ui_date. | Change |
| [ListView](reference/controls/listview.md) | A table with headings. Add rows with ui_add and read a cell with CellOf. | Change |
| [TreeView](reference/controls/treeview.md) | Items below other items that can be opened and closed, like folders. | Change |
| [RichTextBox](reference/controls/richtextbox.md) | A text box with bold words, colors and different sizes. Change the selected text with ui_rich_format and open RTF files with ui_rich_load. | Change |
| [LinkLabel](reference/controls/linklabel.md) | Underlined text that opens a web page or runs your code. | Click |
| [StatusBar](reference/controls/statusbar.md) | A line at the bottom of the window for short messages. Change a part with ui_set_cell. | Click |

## Messages

Show a message, ask a question or let people choose a file.

| Function | Description |
|---|---|
| [MsgBox](reference/functions/msgbox.md) | Shows a message and waits until a button is pressed. |
| [InputBox](reference/functions/inputbox.md) | Asks for one line of text. |
| [InputCancelled](reference/functions/inputcancelled.md) | Tells whether the last InputBox was closed with Cancel. |
| [ShowOpen](reference/functions/showopen.md) | Shows the Windows dialog for opening a file. |
| [ShowSave](reference/functions/showsave.md) | Shows the Windows dialog for saving a file. |
| [ShowFolder](reference/functions/showfolder.md) | Shows the Windows dialog for choosing a folder. |
| [ShowColor](reference/functions/showcolor.md) | Shows the Windows color dialog. |
| [SoundBeep](reference/functions/soundbeep.md) | Plays the standard Windows sound. |
| [PopupMenu](reference/functions/popupmenu.md) | Shows a menu beside the mouse and waits for a choice. |
| [ui_message](reference/functions/ui_message.md) | Shows a message with an OK button. |
| [ui_ask](reference/functions/ui_ask.md) | Asks a question with Yes and No buttons. |
| [ui_open_file](reference/functions/ui_open_file.md) | Shows the dialog for opening a file. |
| [ui_save_file](reference/functions/ui_save_file.md) | Shows the dialog for saving a file. |

## Text

Join, cut, search and change texts.

| Function | Description |
|---|---|
| [Text](reference/functions/text.md) | Builds a text from a pattern and values. |
| [Concat](reference/functions/concat.md) | Joins texts. |
| [Len](reference/functions/len.md) | Counts the characters of a text. |
| [Left](reference/functions/left.md) | Returns the first characters of a text. |
| [Right](reference/functions/right.md) | Returns the last characters of a text. |
| [Mid](reference/functions/mid.md) | Returns a part of a text. |
| [Trim](reference/functions/trim.md) | Removes the spaces that people often type by accident. |
| [LTrim](reference/functions/ltrim.md) | Removes leading spaces. |
| [RTrim](reference/functions/rtrim.md) | Removes trailing spaces. |
| [UCase](reference/functions/ucase.md) | Changes all letters to capitals. |
| [LCase](reference/functions/lcase.md) | Changes all letters to small ones. |
| [StrConv](reference/functions/strconv.md) | Changes the case of a text. |
| [InStr](reference/functions/instr.md) | Finds one text inside another. |
| [InStrRev](reference/functions/instrrev.md) | Finds one text inside another, starting at the end. |
| [Replace](reference/functions/replace.md) | Replaces every match in a text. |
| [StrComp](reference/functions/strcomp.md) | Compares two texts. |
| [StrReverse](reference/functions/strreverse.md) | Turns a text around. |
| [Space](reference/functions/space.md) | Returns a number of spaces. |
| [Repeat](reference/functions/repeat.md) | Repeats a text. |
| [Chr](reference/functions/chr.md) | Returns the character with a given number. |
| [Asc](reference/functions/asc.md) | Returns the number of the first character. |
| [Split](reference/functions/split.md) | Divides a text into parts. |
| [Join](reference/functions/join.md) | Joins an array of texts. |
| [CopyText](reference/functions/copytext.md) | Stores a text in an array. |

## Numbers

Calculate, round and turn text into numbers.

| Function | Description |
|---|---|
| [Format](reference/functions/format.md) | Writes a number or a date the way you want it. |
| [Val](reference/functions/val.md) | Reads a number from a text. |
| [IsNumeric](reference/functions/isnumeric.md) | Checks typed text before you calculate with it. |
| [CStr](reference/functions/cstr.md) | Turns a number into text. |
| [CInt](reference/functions/cint.md) | Rounds a number to a whole one of type int. |
| [Hex](reference/functions/hex.md) | Writes a number with the digits 0 to F. |
| [Oct](reference/functions/oct.md) | Writes a number with the digits 0 to 7. |
| [Abs](reference/functions/abs.md) | Returns the distance from zero. |
| [Sgn](reference/functions/sgn.md) | Returns the sign of a number. |
| [Sqr](reference/functions/sqr.md) | Calculates a square root. |
| [Int](reference/functions/int.md) | Rounds down. |
| [Fix](reference/functions/fix.md) | Cuts off the decimals. |
| [Round](reference/functions/round.md) | Rounds to the nearest value. |
| [Rnd](reference/functions/rnd.md) | Returns a random number. |
| [RandomInt](reference/functions/randomint.md) | Returns a random whole number, for example to roll a die. |
| [Randomize](reference/functions/randomize.md) | Chooses the sequence of random numbers. |
| [IIf](reference/functions/iif.md) | Chooses between two values in one line. |

## Dates and times

Read the clock and calculate with dates.

| Function | Description |
|---|---|
| [Now](reference/functions/now.md) | Returns the date and the time. |
| [Today](reference/functions/today.md) | Returns the date without the time. |
| [TimeOfDay](reference/functions/timeofday.md) | Returns the time without the date. |
| [Timer](reference/functions/timer.md) | Measures how long something takes. |
| [DateSerial](reference/functions/dateserial.md) | Builds a date from its parts. |
| [TimeSerial](reference/functions/timeserial.md) | Builds a time from its parts. |
| [DateValue](reference/functions/datevalue.md) | Reads a date from a text. |
| [IsDate](reference/functions/isdate.md) | Checks typed text before you calculate with it. |
| [Year](reference/functions/year.md) | Returns the year of a date. |
| [Month](reference/functions/month.md) | Returns the month of a date. |
| [Day](reference/functions/day.md) | Returns the day of the month. |
| [Hour](reference/functions/hour.md) | Returns the hour. |
| [Minute](reference/functions/minute.md) | Returns the minute. |
| [Second](reference/functions/second.md) | Returns the second. |
| [Weekday](reference/functions/weekday.md) | Returns the day of the week. |
| [MonthName](reference/functions/monthname.md) | Returns the name of a month. |
| [WeekdayName](reference/functions/weekdayname.md) | Returns the name of a day. |
| [DateAdd](reference/functions/dateadd.md) | Moves a date. |
| [DateDiff](reference/functions/datediff.md) | Counts the time between two dates. |

## Files and folders

Read, write, copy and find files.

| Function | Description |
|---|---|
| [ReadText](reference/functions/readtext.md) | Reads a text file in one step. |
| [WriteText](reference/functions/writetext.md) | Writes a text file in one step. |
| [AppendText](reference/functions/appendtext.md) | Adds text to the end of a file. |
| [FileExists](reference/functions/fileexists.md) | Checks for a file. |
| [FolderExists](reference/functions/folderexists.md) | Checks for a folder. |
| [FileLen](reference/functions/filelen.md) | Returns the size of a file. |
| [FileDateTime](reference/functions/filedatetime.md) | Returns when a file was changed. |
| [FileCopy](reference/functions/filecopy.md) | Copies a file. |
| [RenameFile](reference/functions/renamefile.md) | Renames or moves a file or folder. |
| [Kill](reference/functions/kill.md) | Deletes one file for good. |
| [MkDir](reference/functions/mkdir.md) | Creates a folder. |
| [RmDir](reference/functions/rmdir.md) | Deletes an empty folder. |
| [Dir](reference/functions/dir.md) | Starts a search for files. |
| [DirNext](reference/functions/dirnext.md) | Continues the search that Dir started. |
| [CurDir](reference/functions/curdir.md) | Returns the folder where relative paths start. |
| [ChDir](reference/functions/chdir.md) | Changes the folder where relative paths start. |
| [AppPath](reference/functions/apppath.md) | Returns the folder that contains the running program. |
| [ErrorText](reference/functions/errortext.md) | Explains why the last file or program function failed. |

## Programs and settings

Start programs, remember settings and ask Windows.

| Function | Description |
|---|---|
| [Shell](reference/functions/shell.md) | Starts another program and continues at once. |
| [Launch](reference/functions/launch.md) | Opens something with the program Windows uses for it. |
| [Environ](reference/functions/environ.md) | Reads an environment variable. |
| [ClipboardText](reference/functions/clipboardtext.md) | Reads the clipboard. |
| [SetClipboardText](reference/functions/setclipboardtext.md) | Puts text on the clipboard. |
| [SaveSetting](reference/functions/savesetting.md) | Remembers a value for the next start of your program. |
| [GetSetting](reference/functions/getsetting.md) | Reads a value stored with SaveSetting. |
| [DeleteSetting](reference/functions/deletesetting.md) | Forgets a value stored with SaveSetting. |
| [DoEvents](reference/functions/doevents.md) | Lets the window react while a long loop is running. |
| [Pause](reference/functions/pause.md) | Waits without freezing the window. |

## Working with controls

Read and change the controls on a form.

| Function | Description |
|---|---|
| [TextOf](reference/functions/textof.md) | Reads the text of any control. |
| [ui_text](reference/functions/ui_text.md) | Changes the text of a control. |
| [ui_read](reference/functions/ui_read.md) | Copies the text of a control into an array. |
| [ui_set_int](reference/functions/ui_set_int.md) | Shows a whole number in a control. |
| [ui_get_int](reference/functions/ui_get_int.md) | Reads a whole number from a control and checks it at the same time. |
| [ui_set_number](reference/functions/ui_set_number.md) | Shows a whole number without a sign. |
| [ui_enable](reference/functions/ui_enable.md) | Allows or blocks the use of a control. |
| [ui_visible](reference/functions/ui_visible.md) | Shows or hides a control. |
| [ui_focus](reference/functions/ui_focus.md) | Moves the keyboard focus to a control. |
| [ui_color](reference/functions/ui_color.md) | Changes the color of the text. |
| [ui_back](reference/functions/ui_back.md) | Changes the color behind the text. |
| [ui_tag](reference/functions/ui_tag.md) | Reads the Tag property. |
| [ui_checked](reference/functions/ui_checked.md) | Reads a check box or radio button. |
| [ui_check](reference/functions/ui_check.md) | Changes a check box or radio button. |
| [ui_value](reference/functions/ui_value.md) | Reads a control that holds a number. |
| [ui_position](reference/functions/ui_position.md) | Changes a control that holds a number. |
| [ui_range](reference/functions/ui_range.md) | Changes the smallest and the largest value. |
| [ui_picture](reference/functions/ui_picture.md) | Shows another picture. |
| [ui_directory](reference/functions/ui_directory.md) | Lists the contents of a folder. |
| [ui_date](reference/functions/ui_date.md) | Reads the chosen date. |
| [ui_set_date](reference/functions/ui_set_date.md) | Shows another date. |
| [ui_rich_format](reference/functions/ui_rich_format.md) | Changes the look of the selected text, or of the text typed next. |
| [ui_rich_load](reference/functions/ui_rich_load.md) | Opens a file in a RichTextBox. |
| [ui_rich_save](reference/functions/ui_rich_save.md) | Writes the text of a RichTextBox to a file. |

## Drawing and games

Draw on a PictureBox and ask for the mouse and the keys.

| Function | Description |
|---|---|
| [ui_draw_clear](reference/functions/ui_draw_clear.md) | Fills the whole picture with one color. |
| [ui_draw_line](reference/functions/ui_draw_line.md) | Draws a smooth line with round ends. |
| [ui_draw_circle](reference/functions/ui_draw_circle.md) | Draws a filled circle. |
| [ui_draw_box](reference/functions/ui_draw_box.md) | Draws a filled rectangle. |
| [ui_draw_text](reference/functions/ui_draw_text.md) | Writes words into the picture. |
| [ui_width](reference/functions/ui_width.md) | Tells how wide a control is right now. |
| [ui_height](reference/functions/ui_height.md) | Tells how high a control is right now. |
| [ui_mouse_x](reference/functions/ui_mouse_x.md) | Tells where the mouse is. |
| [ui_mouse_y](reference/functions/ui_mouse_y.md) | Tells where the mouse is. |
| [ui_mouse_down](reference/functions/ui_mouse_down.md) | Tells whether the mouse button is held right now. |
| [ui_key_down](reference/functions/ui_key_down.md) | Tells whether a key is held right now. |

## Lists

Fill list boxes and read the choice.

| Function | Description |
|---|---|
| [ItemOf](reference/functions/itemof.md) | Reads one item of a list. |
| [ui_add](reference/functions/ui_add.md) | Adds an item to a list. |
| [ui_remove](reference/functions/ui_remove.md) | Removes one item from a list. |
| [ui_clear](reference/functions/ui_clear.md) | Removes all items from a list. |
| [ui_count](reference/functions/ui_count.md) | Counts the items of a list. |
| [ui_index](reference/functions/ui_index.md) | Tells which item is selected. |
| [ui_select](reference/functions/ui_select.md) | Selects an item. |
| [ui_selected](reference/functions/ui_selected.md) | Tests one item of a list that allows several selected items. |
| [ui_item](reference/functions/ui_item.md) | Copies one item into an array. |
| [CellOf](reference/functions/cellof.md) | Reads one cell of a table. |
| [ui_set_cell](reference/functions/ui_set_cell.md) | Changes one cell of a table, one item of a list or one part of a status bar. |
| [ui_cell](reference/functions/ui_cell.md) | Copies one cell into an array. |
| [ui_add_child](reference/functions/ui_add_child.md) | Adds an item below another item of a tree. |
| [ui_expand](reference/functions/ui_expand.md) | Opens or closes a branch of a tree. |

## Forms

Open, close and control windows.

| Function | Description |
|---|---|
| [ui_show](reference/functions/ui_show.md) | Opens another form of the project, or brings it to the front. |
| [ui_close](reference/functions/ui_close.md) | Closes a form. |
| [ui_cancel](reference/functions/ui_cancel.md) | Keeps the window open. |
| [ui_key](reference/functions/ui_key.md) | Tells which key was pressed. |

## Database

Work with the records of a Data control.

| Function | Description |
|---|---|
| [ui_db_move](reference/functions/ui_db_move.md) | Moves to another record. |
| [ui_db_new](reference/functions/ui_db_new.md) | Starts an empty record. |
| [ui_db_save](reference/functions/ui_db_save.md) | Stores the bound controls in the current record. |
| [ui_db_delete](reference/functions/ui_db_delete.md) | Deletes the current record. |
| [ui_db_error](reference/functions/ui_db_error.md) | Explains why the last database call failed. |

## ActiveX

Talk to components made by others.

| Function | Description |
|---|---|
| [ui_ax_set](reference/functions/ui_ax_set.md) | Changes a property of an ActiveX component. |
| [ui_ax_get](reference/functions/ui_ax_get.md) | Reads a property of an ActiveX component. |
| [ui_ax_call](reference/functions/ui_ax_call.md) | Calls a method of an ActiveX component. |
| [ui_ax_event](reference/functions/ui_ax_event.md) | Tells which event the component raised. |
| [ui_ax_dispatch](reference/functions/ui_ax_dispatch.md) | Gives advanced code direct access to an ActiveX component. |
