[Documentation](README.md) › **Databases and ActiveX**

# Databases and ActiveX

## Show a database table

`Examples\Contacts.visualc` is a small address book. Open it and press F5. Enter a name and a city, click **Save**, and start the program again: the entry is still there.

1. Put a **Data** control on the form and name it `people`. Set **Source** to `sqlite:+Contacts.db|contacts`. That is the file, a bar, and the table. The plus sign creates the file and the table when they are missing. Without it, the file must exist.
2. Select a text box and set its **Binding** to `people.name`. It now shows the column `name`. Labels show a column without letting people change it. Check boxes store 0 and 1.
3. Click the Data control in the running program to see the next record, or move with code:

```c
void save_click(Main *form)
{
    if (!ui_db_save(form->people)) MsgBox(ui_db_error(form->people), vcExclamation);
}
```

| Function | Purpose |
|---|---|
| [ui_db_new](reference/functions/ui_db_new.md) | Starts an empty record |
| [ui_db_save](reference/functions/ui_db_save.md) | Stores the record on the form |
| [ui_db_delete](reference/functions/ui_db_delete.md) | Removes the record at once, so ask first |
| [ui_db_move](reference/functions/ui_db_move.md) | Goes to another record |
| [ui_db_error](reference/functions/ui_db_error.md) | Says what went wrong |

Good to know:

- A relative file name starts in the folder the program runs in.
- Changed fields must be saved or discarded before moving to another record.
- Each Data control supports 32 bound fields and tables with simple column names.
- Existing tables are never changed. Do not bind a field people can edit to the primary key.
- Rename bindings yourself when you rename the Data control.

## Use an ActiveX component

An ActiveX control is a component that another program installed. VisualC loads 64-bit ones.

1. Put an **ActiveX** control on the form and enter the **ProgID**, for example `Shell.Explorer.2`, or the CLSID in braces.
2. Run the program. The designer itself only shows a placeholder.

```c
ui_ax_set(form->activex1, L"Silent", L"1");
ui_ax_call(form->activex1, L"Navigate", L"about:blank");
```

The component must be registered on every computer that runs your program, together with any license it needs. Only use components you trust. Events arrive without their arguments. 32-bit components and windowless ones are not supported.
