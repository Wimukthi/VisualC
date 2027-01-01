# VisualC 0.1.0  /  Reference

[Guide](README.md) · [Settings](settings.md) · [Build and release](development.md)

Generated from the toolbox, menu forms, dialog forms, and public C declarations. Run `node tools/reference.mjs` after changing them.

## Controls

| Control | Suggested name | Default event | Size in DIP |
|---|---|---|---|
| Button | `button1` | click | 112 × 36 |
| Label | `label1` | click | 112 × 28 |
| TextBox | `text1` | change | 160 × 30 |
| CheckBox | `check1` | click | 144 × 28 |
| Radio | `radio1` | click | 144 × 28 |
| ComboBox | `combo1` | change | 152 × 30 |
| ListBox | `list1` | change | 152 × 104 |
| Edit | `memo1` | change | 192 × 100 |
| Frame | `frame1` | click | 200 × 120 |
| PictureBox | `picture1` | click | 152 × 112 |
| Image | `image1` | click | 100 × 80 |
| HScrollBar | `hscroll1` | change | 160 × 20 |
| VScrollBar | `vscroll1` | change | 20 × 140 |
| Timer | `timer1` | tick | 96 × 32 |
| DriveListBox | `drive1` | change | 180 × 30 |
| DirListBox | `directory1` | change | 184 × 120 |
| FileListBox | `files1` | change | 184 × 120 |
| Shape | `shape1` | click | 112 × 80 |
| Line | `line1` | click | 144 × 24 |
| Data | `data1` | change | 208 × 32 |
| OLE | `ole1` | change | 184 × 100 |
| ActiveX | `activex1` | event | 192 × 80 |

## Commands

| Menu | Command | Shortcut |
|---|---|---|
| File | Open VisualC Source | Ctrl+Shift+V |
| File | New Project | Ctrl+N |
| File | Open Project… | Ctrl+O |
| File | Recent Projects… |  |
| File | Save Project | Ctrl+S |
| File | Save Project As… | Ctrl+Shift+S |
| File | Make Application.exe… |  |
| File | Exit | Alt+F4 |
| Edit | Undo | Ctrl+Z |
| Edit | Redo | Ctrl+Y |
| Edit | Cut | Ctrl+X |
| Edit | Copy | Ctrl+C |
| Edit | Paste | Ctrl+V |
| Edit | Duplicate | Ctrl+D |
| Edit | Delete | Del |
| Edit | Select All | Ctrl+A |
| Edit | Find… | Ctrl+F |
| Edit | Find Next | F3 |
| Edit | Replace… | Ctrl+H |
| Edit | Go to Line… | Ctrl+G |
| Edit | Toggle Block | Ctrl+Shift+M |
| Edit | Fold Definitions | Ctrl+Shift+F |
| Edit | Expand All | Ctrl+Shift+U |
| View | Form Designer | Shift+F7 |
| View | View Code | F7 |
| View | State Header |  |
| View | Toolbox | Ctrl+T |
| View | Project Explorer | Ctrl+R |
| View | Properties Window | F4 |
| View | Form Layout |  |
| View | Output | Ctrl+L |
| View | Standard Toolbar |  |
| View | Layout Toolbar |  |
| Project | New dockable window |  |
| Project | New menu |  |
| Project | New toolbar |  |
| Project | New command |  |
| Project | Project Properties… | Alt+Enter |
| Project | Add Form | Ctrl+M |
| Project | Next Form | Ctrl+PgDn |
| Project | Previous Form | Ctrl+PgUp |
| Project | Set as Startup Form |  |
| Project | Remove Form… |  |
| Project | Form Properties |  |
| Project | Default Event | Enter |
| Project | More Properties… | Ctrl+Enter |
| Project | Form Options… |  |
| Project | Application Menu… |  |
| Project | Edit MainState |  |
| Project | Source Files… |  |
| Project | Make Application.exe… |  |
| Insert | Button |  |
| Insert | Label |  |
| Insert | TextBox |  |
| Insert | CheckBox |  |
| Insert | Radio Button |  |
| Insert | ComboBox |  |
| Insert | ListBox |  |
| Insert | Multiline Text |  |
| Insert | Frame |  |
| Insert | PictureBox |  |
| Insert | Image |  |
| Insert | HScrollBar |  |
| Insert | VScrollBar |  |
| Insert | Timer |  |
| Insert | DriveListBox |  |
| Insert | DirListBox |  |
| Insert | FileListBox |  |
| Insert | Shape |  |
| Insert | Line |  |
| Insert | Data |  |
| Insert | OLE |  |
| Insert | ActiveX |  |
| Format | Center Horizontally |  |
| Format | Center Vertically |  |
| Format | Align Left |  |
| Format | Align Right |  |
| Format | Align Top |  |
| Format | Align Bottom |  |
| Format | Same Width |  |
| Format | Same Height |  |
| Format | Space Evenly Across |  |
| Format | Space Evenly Down |  |
| Format | Bring to Front |  |
| Format | Send to Back |  |
| Format | Snap to Grid |  |
| Format | Zoom In | Ctrl++ |
| Format | Zoom Out | Ctrl+− |
| Format | Actual Size |  |
| Run | Start | F5 |
| Run | Stop | Shift+F5 |
| Run | Rebuild VisualC |  |
| Debug | Debug / Continue | Ctrl+F5 |
| Debug | Toggle Breakpoint | F9 |
| Debug | Step Over | F10 |
| Debug | Step Into | F11 |
| Debug | Pause |  |
| Debug | Stop Debugging | Shift+F5 |
| Tools | Settings… | Ctrl+, |
| Tools | Complete Symbol | Ctrl+Space |
| Tools | Parameter Info | Ctrl+Shift+Space |
| Tools | Find References | Shift+F12 |
| Tools | Symbol Type | Ctrl+K |
| Tools | Go to Definition | F12 |
| Tools | Check C | Ctrl+Shift+D |
| Tools | Cycle Theme |  |
| Tools | Snap to Grid |  |
| Window | Main.form | Shift+F7 |
| Window | Main.c | F7 |
| Window | state.h |  |
| Window | Reset Window Layout |  |
| Help | VisualC Guide |  |
| Help | Check for Updates… |  |
| Help | Keyboard Shortcuts | F1 |
| Help | About VisualC |  |

## Dialog fields

- Export name
- Version
- Startup form
- Appearance
- Optimization
- Warnings
- Warning level
- Major.Minor.Patch
- Applies to all forms
- Include debug symbols in release builds
- Theme
- Editor size
- Tab width
- Grid spacing
- BEHAVIOR
- Syntax highlighting
- Automatic completion
- Live C diagnostics
- Show output on build errors
- Confirm control deletion
- Restore window layout
- Check for updates at startup

## Runtime interface

Declarations generated in `Main.ui.h`. Database and ActiveX helpers require their corresponding control in the project.

```c
void ui_set_number(UiControl,unsigned);
void ui_set_int(UiControl,int);
int ui_get_int(UiControl,int *);
void ui_text(UiControl,const wchar_t *);
int ui_read(UiControl,wchar_t *,int);
int ui_checked(UiControl);
void ui_check(UiControl,int);
void ui_enable(UiControl,int);
void ui_visible(UiControl,int);
void ui_focus(UiControl);
int ui_index(UiControl);
int ui_select(UiControl,int);
int ui_add(UiControl,const wchar_t *);
int ui_remove(UiControl,int);
void ui_clear(UiControl);
int ui_count(UiControl);
int ui_item(UiControl,int,wchar_t *,int);
void ui_message(const wchar_t *);
int ui_ask(const wchar_t *);
int ui_open_file(wchar_t *,int,const wchar_t *);
int ui_save_file(wchar_t *,int,const wchar_t *);
int ui_show(int);
void ui_close(int);
int ui_key(void);
void ui_cancel(void);
int ui_value(UiControl);
void ui_position(UiControl,int);
int ui_picture(UiControl,const wchar_t *);
void ui_directory(UiControl,const wchar_t *,int);
int ui_db_move(UiControl,int);
int ui_db_new(UiControl);
int ui_db_save(UiControl);
int ui_db_delete(UiControl);
const wchar_t *ui_db_error(UiControl);
int ui_ax_set(UiControl,const wchar_t *,const wchar_t *);
int ui_ax_get(UiControl,const wchar_t *,wchar_t *,int);
int ui_ax_call(UiControl,const wchar_t *,const wchar_t *);
long ui_ax_event(UiControl);
void *ui_ax_dispatch(UiControl);
```
