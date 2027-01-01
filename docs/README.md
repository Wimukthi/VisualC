# VisualC documentation

Draw a window, double-click a button and write what it does. VisualC turns it into a small Windows program written in C.

![The VisualC window](images/designer.png)

| New here? | Looking something up? | Stuck? |
|---|---|---|
| [Your first program](getting-started.md) | [All functions and controls](reference.md) | [Errors explained](errors.md) |
| [Tutorial: a booking form](tutorial-booking.md) | [Properties](reference/properties.md) | [Find bugs with the debugger](debugging.md) |
| [Write code](code-editor.md) | [Menus and shortcuts](reference/commands.md) | [Installation problems](installation.md#troubleshooting) |

> [!TIP]
> The same documentation is part of VisualC. Press **F1** to open it with a contents tree and a search box. It works without an internet connection.

## What it runs on

VisualC and the programs you make need 64-bit Windows 10, version 1809 or later, or Windows 11. See [Windows versions](installation.md#windows-versions).

## Contents

<!-- contents -->

### Get started

- [Your first program](getting-started.md)
- [Tutorial: a booking form](tutorial-booking.md)
- [Install VisualC](installation.md)

### Build programs

- [Design a form](designer.md)
- [Write code](code-editor.md)
- [Find bugs with the debugger](debugging.md)
- [Menus, pictures, events and files](projects.md)
- [Databases and ActiveX](data.md)
- [Settings and project properties](settings.md)

### Reference

- [Overview](reference.md)
- **Controls**: [Button](reference/controls/button.md), [Label](reference/controls/label.md), [TextBox](reference/controls/textbox.md), [CheckBox](reference/controls/checkbox.md), [Radio](reference/controls/radio.md), [ComboBox](reference/controls/combobox.md), [ListBox](reference/controls/listbox.md), [Multiline](reference/controls/edit.md), [Frame](reference/controls/frame.md), [PictureBox](reference/controls/picturebox.md), [Image](reference/controls/image.md), [HScrollBar](reference/controls/hscrollbar.md), [VScrollBar](reference/controls/vscrollbar.md), [Timer](reference/controls/timer.md), [DriveListBox](reference/controls/drivelistbox.md), [DirListBox](reference/controls/dirlistbox.md), [FileListBox](reference/controls/filelistbox.md), [Shape](reference/controls/shape.md), [Line](reference/controls/line.md), [Data](reference/controls/data.md), [OLE](reference/controls/ole.md), [ActiveX](reference/controls/activex.md)
- **Messages**: [MsgBox](reference/functions/msgbox.md), [InputBox](reference/functions/inputbox.md), [InputCancelled](reference/functions/inputcancelled.md), [ShowOpen](reference/functions/showopen.md), [ShowSave](reference/functions/showsave.md), [ShowFolder](reference/functions/showfolder.md), [ShowColor](reference/functions/showcolor.md), [SoundBeep](reference/functions/soundbeep.md), [ui_message](reference/functions/ui_message.md), [ui_ask](reference/functions/ui_ask.md), [ui_open_file](reference/functions/ui_open_file.md), [ui_save_file](reference/functions/ui_save_file.md)
- **Text**: [Text](reference/functions/text.md), [Concat](reference/functions/concat.md), [Len](reference/functions/len.md), [Left](reference/functions/left.md), [Right](reference/functions/right.md), [Mid](reference/functions/mid.md), [Trim](reference/functions/trim.md), [LTrim](reference/functions/ltrim.md), [RTrim](reference/functions/rtrim.md), [UCase](reference/functions/ucase.md), [LCase](reference/functions/lcase.md), [StrConv](reference/functions/strconv.md), [InStr](reference/functions/instr.md), [InStrRev](reference/functions/instrrev.md), [Replace](reference/functions/replace.md), [StrComp](reference/functions/strcomp.md), [StrReverse](reference/functions/strreverse.md), [Space](reference/functions/space.md), [Repeat](reference/functions/repeat.md), [Chr](reference/functions/chr.md), [Asc](reference/functions/asc.md), [Split](reference/functions/split.md), [Join](reference/functions/join.md), [CopyText](reference/functions/copytext.md)
- **Numbers**: [Format](reference/functions/format.md), [Val](reference/functions/val.md), [IsNumeric](reference/functions/isnumeric.md), [CStr](reference/functions/cstr.md), [CInt](reference/functions/cint.md), [Hex](reference/functions/hex.md), [Oct](reference/functions/oct.md), [Abs](reference/functions/abs.md), [Sgn](reference/functions/sgn.md), [Sqr](reference/functions/sqr.md), [Int](reference/functions/int.md), [Fix](reference/functions/fix.md), [Round](reference/functions/round.md), [Rnd](reference/functions/rnd.md), [RandomInt](reference/functions/randomint.md), [Randomize](reference/functions/randomize.md), [IIf](reference/functions/iif.md)
- **Dates and times**: [Now](reference/functions/now.md), [Today](reference/functions/today.md), [TimeOfDay](reference/functions/timeofday.md), [Timer](reference/functions/timer.md), [DateSerial](reference/functions/dateserial.md), [TimeSerial](reference/functions/timeserial.md), [DateValue](reference/functions/datevalue.md), [IsDate](reference/functions/isdate.md), [Year](reference/functions/year.md), [Month](reference/functions/month.md), [Day](reference/functions/day.md), [Hour](reference/functions/hour.md), [Minute](reference/functions/minute.md), [Second](reference/functions/second.md), [Weekday](reference/functions/weekday.md), [MonthName](reference/functions/monthname.md), [WeekdayName](reference/functions/weekdayname.md), [DateAdd](reference/functions/dateadd.md), [DateDiff](reference/functions/datediff.md)
- **Files and folders**: [ReadText](reference/functions/readtext.md), [WriteText](reference/functions/writetext.md), [AppendText](reference/functions/appendtext.md), [FileExists](reference/functions/fileexists.md), [FolderExists](reference/functions/folderexists.md), [FileLen](reference/functions/filelen.md), [FileDateTime](reference/functions/filedatetime.md), [FileCopy](reference/functions/filecopy.md), [RenameFile](reference/functions/renamefile.md), [Kill](reference/functions/kill.md), [MkDir](reference/functions/mkdir.md), [RmDir](reference/functions/rmdir.md), [Dir](reference/functions/dir.md), [DirNext](reference/functions/dirnext.md), [CurDir](reference/functions/curdir.md), [ChDir](reference/functions/chdir.md), [AppPath](reference/functions/apppath.md), [ErrorText](reference/functions/errortext.md)
- **Programs and settings**: [Shell](reference/functions/shell.md), [Launch](reference/functions/launch.md), [Environ](reference/functions/environ.md), [ClipboardText](reference/functions/clipboardtext.md), [SetClipboardText](reference/functions/setclipboardtext.md), [SaveSetting](reference/functions/savesetting.md), [GetSetting](reference/functions/getsetting.md), [DeleteSetting](reference/functions/deletesetting.md), [DoEvents](reference/functions/doevents.md), [Pause](reference/functions/pause.md)
- **Working with controls**: [TextOf](reference/functions/textof.md), [ui_text](reference/functions/ui_text.md), [ui_read](reference/functions/ui_read.md), [ui_set_int](reference/functions/ui_set_int.md), [ui_get_int](reference/functions/ui_get_int.md), [ui_set_number](reference/functions/ui_set_number.md), [ui_enable](reference/functions/ui_enable.md), [ui_visible](reference/functions/ui_visible.md), [ui_focus](reference/functions/ui_focus.md), [ui_color](reference/functions/ui_color.md), [ui_back](reference/functions/ui_back.md), [ui_tag](reference/functions/ui_tag.md), [ui_checked](reference/functions/ui_checked.md), [ui_check](reference/functions/ui_check.md), [ui_value](reference/functions/ui_value.md), [ui_position](reference/functions/ui_position.md), [ui_range](reference/functions/ui_range.md), [ui_picture](reference/functions/ui_picture.md), [ui_directory](reference/functions/ui_directory.md)
- **Lists**: [ItemOf](reference/functions/itemof.md), [ui_add](reference/functions/ui_add.md), [ui_remove](reference/functions/ui_remove.md), [ui_clear](reference/functions/ui_clear.md), [ui_count](reference/functions/ui_count.md), [ui_index](reference/functions/ui_index.md), [ui_select](reference/functions/ui_select.md), [ui_selected](reference/functions/ui_selected.md), [ui_item](reference/functions/ui_item.md)
- **Forms**: [ui_show](reference/functions/ui_show.md), [ui_close](reference/functions/ui_close.md), [ui_cancel](reference/functions/ui_cancel.md), [ui_key](reference/functions/ui_key.md)
- **Database**: [ui_db_move](reference/functions/ui_db_move.md), [ui_db_new](reference/functions/ui_db_new.md), [ui_db_save](reference/functions/ui_db_save.md), [ui_db_delete](reference/functions/ui_db_delete.md), [ui_db_error](reference/functions/ui_db_error.md)
- **ActiveX**: [ui_ax_set](reference/functions/ui_ax_set.md), [ui_ax_get](reference/functions/ui_ax_get.md), [ui_ax_call](reference/functions/ui_ax_call.md), [ui_ax_event](reference/functions/ui_ax_event.md), [ui_ax_dispatch](reference/functions/ui_ax_dispatch.md)
- [Properties](reference/properties.md)
- [Constants](reference/constants.md)
- [Menus and shortcuts](reference/commands.md)
- [Errors explained](errors.md)

### Change VisualC itself

- [Design the IDE with itself](designing-visualc.md)
- [Build from source](development.md)
<!-- /contents -->
