[Documentation](README.md) › **Design a form**

# Design a form

A form is a window of your program. You draw it with the mouse, and VisualC writes the C code that creates it.

![The form designer](images/designer.png)

## Place controls

| To | Do this |
|---|---|
| Add a control | Drag it from the toolbox, or double-click it there. |
| Move it | Drag it, or use the arrow keys. Ctrl+arrow moves by eight units. |
| Move it freely | Hold **Alt** while dragging. The grid is ignored. |
| Resize it | Drag a corner, or press Shift+arrow. |
| Select several | Drag a box around them, or Ctrl+click each one. |
| Select a covered control | Click its name in **Document Outline** below the toolbox. |
| Copy it | Ctrl+D duplicates. Ctrl+C and Ctrl+V work across forms. |
| Take back a mistake | Ctrl+Z. |

Sizes are in units of 1/96 inch. Windows enlarges them on sharper screens, so a form looks the same everywhere.

## Put controls on tab pages

A **TabControl** holds several pages in one place. Write their names into its **Tabs** property, for example `General|Details`.

![A tab control and other controls in the designer](images/gallery-design.png)

1. Click a tab in the designer to bring its page to the front.
2. Drop controls inside the tab control. They belong to the page you see.
3. Move the tab control, and its controls move with it. Delete it, and they are deleted, too.

Drag a control out of the tab control, and it belongs to the form again. Your program changes pages by itself. You need no code for it.

## Change properties

Click a control and look at the **Properties** window.

![Properties with an explanation below the list](images/properties.png)

- The lines below the list explain the selected row.
- Type a value and press Enter. Esc brings the old value back.
- A row with Yes or No changes when you click its value. ▾ opens a list, … opens a dialog and → writes the code for an event.
- Values that differ from the normal ones are shown in blue.
- With several controls selected, a change applies to all of them.

The [control pages](reference.md#controls) list the properties of each control. [All properties](reference/properties.md) explains them in one place.

## Pictures and the window itself

The designer shows the pictures your program will have.

![A form with an icon, a button with a picture and a label with several lines](images/looks.png)

| Property | On | Effect |
|---|---|---|
| **Icon** | The form | The picture in the title bar and the taskbar. The icon of the first form is also the icon of the exe file. |
| **Picture** | Button | A small picture beside the words. |
| **Minimum width**, **Maximum width** and the same for the height | The form | How small or large people can make the window. |
| **Close box**, **Title bar**, **In taskbar** | The form | Remove parts of the window that your program does not need. |
| **Several lines**, **Ellipsis** | Label | Break long text into lines, or end it with three dots. |

PNG, JPEG, GIF, BMP and ICO files work. They are stored inside your program.

## Line controls up

Select several controls. The one you selected last leads, and the others follow it. Use the **Format** menu or the Layout toolbar:

- **Align** moves edges to one line.
- **Same Width** and **Same Height** copy the size.
- **Space** makes the gaps equal.
- **Center** puts the selection in the middle of the form.

## Let controls follow the window

People resize windows. The **Anchor** property decides what a control does then:

| Anchor | Effect |
|---|---|
| `-` | Stays where it is |
| `x` | Grows wider with the window |
| `y` | Grows taller with the window |
| `xy` | Fills the window |
| `r` | Follows the right edge |
| `b` | Follows the bottom edge |
| `rb` | Stays in the bottom right corner |

## Work with tabs

Each file has a tab above the form. Click × or press **Ctrl+F4** to close one. Middle-clicking works too. Closing a tab never deletes the file. Open it again in Project Explorer.

## Add more windows

Press **Ctrl+M** for another form. Show it from your code with `ui_show(2);` and hide it with `ui_close(2);`. The star in Project Explorer marks the form that opens first. Change it with **Project → Set as Startup Form**. Closing that form ends the program.

`Examples\Clock.visualc` shows two windows that work together.

## Arrange VisualC itself

![Panels at the sides and below the form](images/dock-bottom.png)

| To | Do this |
|---|---|
| Change the size of a panel | Drag the edge between two panels, or between a panel and the form. Double-click the edge for the normal size. |
| Move a panel | Drag its title. A blue area shows where it will go: beside another panel, below the form, or on top of a panel as a tab. |
| Let a panel float | Drag its title to a free place. Double-click the title to put it back. |
| Hide or show a panel | Click × in its title, or use the **View** menu. |
| Make room for long property names | Drag the line between the names and the values. |
| Make room for the explanation | Drag the line above it. |
| Start over | **Window → Reset Window Layout** |

VisualC remembers the arrangement. A right click offers what fits the place under the pointer: a tab, a line number, a file, a property, a panel or a toolbar.

### Choose your own toolbar buttons

Right-click a toolbar and choose **Customize Toolbars**, or find it in the **View** menu.

![The Customize Toolbars window](images/customize.png)

1. Choose a toolbar on the left.
2. Find a command and press **Add**. **Separator** adds a thin line.
3. Change the order with **Move up** and **Move down**.

**Original buttons** brings back the toolbar VisualC came with.
