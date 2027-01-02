[Documentation](README.md) › **Settings and project properties**

# Settings and project properties

Press **Ctrl+,** or choose **Tools → Settings** to change how VisualC looks and works. The settings belong to your Windows account. **Restore defaults** brings back the original values, and nothing changes until you press OK.

## Settings

<!-- settings -->

### General

The window itself.

![The General page of Settings](images/options.png)

| Setting | Starts as | Effect |
|---|---|---|
| **Theme** | Follow Windows | Colors of the whole window. Follow Windows changes together with the Windows setting. Choices: Follow Windows, Light, Dark. |
| **Remember the window layout** | On | Opens VisualC with the same panels in the same places as last time. |
| **Show tips under the pointer** | On | Explains buttons, tools and properties when the pointer rests on them. |
| **Check for updates at startup** | On | Looks for a new version on GitHub. Nothing is installed without asking. |


### Code editor

Font and layout of the code.

![The Code editor page of Settings](images/options-editor.png)

| Setting | Starts as | Effect |
|---|---|---|
| **Font** | Consolas | The typeface of the code. Only fonts with equally wide letters are listed. |
| **Font size** | 16 pixels | The height of the letters. From 8 to 32. |
| **Tab width** | 4 spaces | How many spaces the Tab key inserts. From 1 to 8. |
| **Line numbers** | On | Shows numbers beside the code. Breakpoints and folding stay available without them. |
| **Word wrap** | Off | Continues long lines in the next row, so you never scroll sideways. |
| **Object and event lists** | On | Shows two lists above the code. Choose a control on the left and one of its events on the right. |
| **Suggest names while typing** | On | Opens a list of matching names. Tab or Enter accepts one. |


### Colors

Color scheme of the code.

![The Colors page of Settings](images/options-colors.png)

| Setting | Starts as | Effect |
|---|---|---|
| **Color scheme** | Follow the theme | One of 12 ready-made schemes: VisualC Light, VisualC Dark, Classic Basic, Blue and White, Evening, Solarized Light, Solarized Dark, Candy, Midnight, Paper, Green Screen, High Contrast. |
| **My own colors** |  | Click any of the eight colors to change it. The sample shows the result. |
| **Color the code** | On | Shows keywords, text, numbers and comments in different colors. |


### Errors and help

What VisualC checks while you type.

![The Errors and help page of Settings](images/options-errors.png)

| Setting | Starts as | Effect |
|---|---|---|
| **Check while typing** | On | Looks for mistakes shortly after you stop typing and underlines them. |
| **Check when leaving a line** | On | Checks at once when the caret moves to another line. |
| **Watch out for memory mistakes** | On | Follows every way through your code while you type and warns about writing past the end of an array, using freed memory, forgetting free, missing NULL checks and values that were never set. |
| **Explain errors in plain words** | On | Adds a short explanation and the usual solution to the compiler message. |
| **Help for the word under the pointer** | On | Describes functions and errors when the pointer rests on them. |
| **Show Output when a build fails** | On | Opens the Output panel with the compiler messages. |


### Form designer

Placing and sizing controls.

![The Form designer page of Settings](images/options-designer.png)

| Setting | Starts as | Effect |
|---|---|---|
| **Grid spacing** | 8 pixels | The distance between two grid points. From 2 to 32. |
| **Snap to the grid** | On | Moves controls in steps of one grid point. Hold Alt to move freely. |
| **Show the grid** | On | Draws the grid points on the form. |
| **Ask before deleting controls** | Off | Shows a question when you press Delete. Undo brings controls back either way. |


### Projects

Saving and starting.

![The Projects page of Settings](images/options-projects.png)

| Setting | Starts as | Effect |
|---|---|---|
| **Save automatically** | Off | Saves projects that already have a file name. A new project still asks for one. Choices: Off, When I switch to another program, Every minute, Every 5 minutes, Every 10 minutes. |
| **Stop at memory mistakes while running** | On | Start (F5) watches every use of memory. When your program writes past the end of an array or uses freed memory, it stops and the editor shows the line. Exported programs run at full speed without this. |
| **Save before starting** | Off | Saves the project each time you press F5. |
| **Open the last project at startup** | Off | Continues where you left off. |
| **Add built-in functions to new forms** | On | New code starts with #include "vc.h", so MsgBox, Format and the others work at once. |

<!-- /settings -->

Windows stores the settings under `HKEY_CURRENT_USER\Software\VisualC\Options`. The places of the panels are kept in `build\workspace.ini`. A high-contrast theme of Windows takes priority over every color here. Windows draws the dialogs for opening files and choosing colors itself.

## Project → Project Properties

Press **Alt+Enter**. Click OK, then **Ctrl+S** to persist the settings with the form project.

![Project properties](images/project.png)

| Field | How it changes the app |
| --- | --- |
| Export name | Suggested EXE filename and product metadata. Use up to 48 letters, numbers, underscores or hyphens. |
| Version | Three integers from 0 to 65535, such as `1.2.0`. Written to the Windows version resource. |
| Startup form | The first window. Closing it ends the application's message loop. |
| Appearance | Select system, light or dark for all generated forms independently of the IDE. |
| Optimization | Choose speed **/O2**, size **/O1** or disabled **/Od**. Debug sessions use **/Od**. |
| Warnings | Choose whether warnings fail compilation. Strict mode is on by default. |
| Warning level | High **/W4** or standard **/W3**. |
| Release symbols | Compile with **/Z7** and generate a PDB. Export tries to copy it beside the EXE with an additional `.pdb` suffix. An existing symbol file is preserved. |

The bundled LLVM toolchain maps these options to Clang equivalents. Speed, size and unoptimized builds use `-O2`, `-Os` and `-O0`. Strict mode adds `-Werror`, and release symbols use CodeView and a PDB.

Keep symbol files private when they contain local paths or source information. Distribute the exported EXE and any external assets, databases or required registered components.
