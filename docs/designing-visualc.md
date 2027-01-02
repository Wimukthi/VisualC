[Documentation](README.md) › **Design the IDE with itself**

# Design VisualC in VisualC

Open **File → Open VisualC Source**. Click **Designer forms ▾** in Project Explorer to open the 32 built-in designs or create your own. The four creation actions in this picker follow the captions and order in **ProjectMenu.form**. They appear in the **Project** menu in source mode. Use **Ctrl+S** to save the active file and **F5** to build and launch a separate copy. The parent and child share the editable files. Close the child before rebuilding from the same parent.

![VisualC showing the editable main window and its docked regions](images/shell-design.png)

Double-click a pane in **Main.form** to open its design. Double-click the top strip to open **MenuBar.form**, then a heading to open its commands. Use **F7** on a design to inspect its C implementation.

## Build a command and use it in three places

![A rebuilt VisualC with a Quick tools dock, Actions menu and Workspace toolbar](images/extensions.png)

This screenshot comes from the native integration test. The **Stress** button on the first toolbar exercises a separate command with a high file number. The next steps create **Quick tools**, **Actions** and **Workspace**.

1. Choose **Designer forms ▾ → New command**. Enter **Show log** in the selected **Title** field. Press Enter and save. The starter command toggles Output and then writes a message to the status line.
2. Choose **New dockable window**, name it **Quick tools** and press Enter. Select its button and click **Choose action…** in Properties. Pick **Show log** and save.
3. Choose **New menu**, name it **Actions** and bind the starter button to **Show log**. Repeat with **New toolbar** and the title **Workspace**. Save each design.
4. Press **F5**. In the new IDE, run **Actions → Show log**, click the toolbar button and try the button in Quick tools. Each invokes the same command. Double-click the pane title to float or dock it. Close it and reopen it from **Window**.

### Design rules

| New item | How to edit it |
|---|---|
| Dockable window | Drag in buttons, labels, single-line or multiline text, check boxes, radio buttons, combo boxes and lists. Use **Anchor** for resizing. Buttons, check boxes and radio buttons can invoke actions. Use a pipe between list choices. |
| Menu | The form title becomes the heading after the built-in menus. Buttons appear in vertical order. Selecting an item runs its action. Labels insert separators. The **»** button opens headings that do not fit. |
| Toolbar | Buttons pack left to right. Their width reserves room for icons and text. Strips share rows and wrap when necessary. Click a title for the complete action list. The **»** button opens extra strips. |
| Command | Buttons are steps, ordered by vertical position. Each Label writes its text to the status line. Steps can run built-in actions or toggle custom panes and toolbars. Sequences cannot call other sequences. An unavailable action, build or exit stops the sequence. |

Select the form background to rename a design. Renaming preserves bindings and individual button captions. To change a button caption separately, edit **Text**. Custom commands and visibility toggles appear in the picker before the next build. The running shell changes after recompilation. **Window** lists the compiled commands, panes and toolbars. When the dock stack fills, choose a pane there to bring it into view.

### Optional native handler

For behavior beyond the visual steps, select the command form background and click **Edit C handler…** in Properties. VisualC creates a C function, opens it for editing and connects it automatically. Press **F7** to return to the design. The function runs after the steps finish. Remove the starter steps if you only want the C function.

The source catalog, control lists and application form collections grow on demand. There is no preset design or control count. Very large designs still use memory for undo snapshots and native controls use Windows handles. The number in each **CustomNN** filename is its permanent identity. Keep the filenames intact when sharing the project, including any matching command **.inc** files. The IDE tracks titles independently. After **Custom99**, numbering continues with **Custom100**. Gaps are safe. The compiler packs the existing files into consecutive runtime slots.

## Add a command to a built-in window

1. Open **Properties.form** and drag a Button to an unused area. Keep the existing named fields in place.
2. In the button’s properties, choose **Choose action…** and select your command. Save and press **F5**.
3. Click the button in the child IDE. You can bind the same command to additional buttons in **About.form**, **StandardBar.form** and **ToolsMenu.form**. None of these actions require a C registration.

Built-in and new windows use the same control factory for additional fields. Keep new controls clear of live areas such as the code editor and the scrolling property list.

## Try a toolbar change

1. Open **StandardBar.form**. Select the wide Start button. Change **Text** to **Run** and press Enter. Drag the button to change its position relative to Stop.
2. To add a command, drag a **Button** into the strip. Select **Choose action…** in Properties. Pick a command and give it enough width for its icon. A width of 34 works for an icon alone. Clear **Text** for an icon without a caption.
3. Save and press **F5**. Check the new toolbar in the child window. Hover over the button for the action name and keyboard shortcut.
4. Double-click a command in the designer to visit its C implementation. **F7** takes you back to the last form. **Ctrl+Page Down** and **Ctrl+Page Up** cycle through the source files.

## Find the right form

| Edit | Designer files | How the layout works |
|---|---|---|
| Workspace | [Main](../ide/Main.form) | The design shows Output expanded. Closing a pane returns space to the workspace. The source area hosts either code or the designer. |
| Docked windows | [Toolbox](../ide/Toolbox.form), [Explorer](../ide/Explorer.form), [Properties](../ide/Properties.form), [Form Layout](../ide/FormLayout.form) | Move toolbox entries vertically to change their order. The explorer and outline fill their lists from the active project. |
| Code window | [Editor](../ide/Editor.form) | Set the tab bounds, gutter, document rectangle, search box and completion list size. The suggestion list follows the caret at runtime. |
| Dialogs | [Settings](../ide/Settings.form), [Project](../ide/Project.form), [About](../ide/About.form), [Functions](../ide/Functions.form), [Find and Replace](../ide/FindReplace.form) | Windows uses two designer units per dialog unit and scales to the dialog font. The dialog procedure supplies live values and choices. Settings creates the rows of its pages from [options.def](../ide/options.def). |
| Menu headings | [MenuBar](../ide/MenuBar.form) | Rename, resize and reorder the eleven headings horizontally. Their control names keep each heading attached to its menu and Alt key. |
| Menu items | **FileMenu.form** through **HelpMenu.form**, [ContextMenu](../ide/ContextMenu.form) and [EditorMenu](../ide/EditorMenu.form) | Buttons sort top to bottom. A Label becomes a separator. The runtime packs rows together. |
| Toolbars | [StandardBar](../ide/StandardBar.form) and [LayoutBar](../ide/LayoutBar.form) | Buttons sort left to right and pack to their designed widths. Use a Label for a spacer with a divider. |

![Settings dialog open in VisualC’s own designer](images/dialog-design.png)

## What stays in native C

The designer controls layout and command assignment. C supplies behavior, custom painting, docking, keyboard handling and data. Windows supplies the system file pickers. The designer preview uses sample text for live data and represents custom surfaces with ordinary controls.

- Use lowercase control names starting with a letter. Digits and underscores can follow it. Keep required control names and types from [roles.def](../ide/roles.def). This includes the editor, status label, docking regions, dialog fields and menu headings. VisualC checks them before saving. Use **Designer forms ▾** to add your own panes or headings.
- To add behavior, edit the relevant C source in Project Explorer. Dialog procedures live in [settings.inc](../ide/settings.inc). Extra dialog controls receive IDs starting at 1000 plus their zero-based row index. Use the action picker for extra buttons, check boxes and radio buttons. The generated event binding follows the control when its row changes. The About form paints its own header in `about_art` and substitutes `{version}` and `{build}` in the corresponding labels.
- [extensions.h](../ide/extensions.h) discovers all designer files. [custom.inc](../ide/custom.inc) handles execution, docking and toolbar layout. The editor stores the stable action key with the button. The build resolves the key to a numeric ID.
- The first line of each built-in form identifies its role. For example, `@pane 2 properties` connects the Properties renderer, `@bar 0 toolbar` identifies the main toolbar and `@dialog 102` identifies a dialog resource. Saving a design preserves this metadata. Both compiler scripts build [generate.c](../ide/generate.c) before compiling the IDE. It writes **designer.h**, **designer.rc** and **handlers.inc** into the target directory. Edit the forms to make lasting changes. **check.cmd** compares these outputs byte for byte across two generations.

If a source file changes on disk while you edit it, save is blocked. Keep a copy of your changes, reopen the file and reapply them to the latest version.
