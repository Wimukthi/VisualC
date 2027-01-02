[Documentation](README.md) › **Tutorial: a booking form**

# Tutorial: a booking form

This program books a table in a restaurant. It checks what people type, remembers their name and stores each booking in a file. It is included as `Examples\Booking.visualc`, so you can open it and read along.

![The finished booking form](images/booking.png)

## 1. Draw the form

Choose **File → Open Project** and open `Examples\Booking.visualc`. Click the controls one after another and look at their properties. None of these needed any code:

| Control | Property | Effect |
|---|---|---|
| `name` | Placeholder: `Your full name` | Gray help text while the box is empty |
| `name` | Max length: `60` | Longer names cannot be typed |
| `guests` | Minimum `1`, Maximum `12` | The slider only offers real group sizes |
| `book` | Default: `Yes` | The Enter key presses it |
| Close button | Cancel: `Yes` | The Esc key presses it |
| The form | Maximize box: `No` | The window cannot fill the screen |

![The Properties window with the Placeholder row selected and explained](images/properties.png)

## 2. Fill in starting values

Code that runs when the window opens belongs to the **Load** event of the form. Choose **Form** on the left above the code and **Load** on the right.

```c
void form_load(Main *form)
{
    /* Remember the name from the last visit. */
    ui_text(form->name, GetSetting(L"Booking", L"Guest", L"Name"));
    ui_text(form->date, Format(DateAdd(L"d", 1, Today()), L"yyyy-mm-dd"));
    show_price(form);
}
```

[GetSetting](reference/functions/getsetting.md) reads a value that an earlier run stored with [SaveSetting](reference/functions/savesetting.md). [DateAdd](reference/functions/dateadd.md) finds tomorrow and [Format](reference/functions/format.md) writes it as text.

## 3. React while people type

Each control has events of its own. Choose the control on the left and the event on the right.

![The event list of the name box](images/events.png)

The **Leave** event runs when the keyboard focus moves on. It is the right moment to tidy up a name:

```c
void name_leave(Main *form)
{
    ui_text(form->name, StrConv(Trim(TextOf(form->name)), vcProperCase));
}
```

## 4. Check the input and ask

```c
if (!Len(name) || !IsDate(TextOf(form->date)) || !Len(seat)) {
    MsgBox(L"Please enter your name, a date and where you would like to sit.", vcExclamation);
    return;
}
```

![The message that appears when something is missing](images/bookbox.png)

`return` leaves the function, so nothing is booked until everything is there. A second [MsgBox](reference/functions/msgbox.md) asks before the booking is stored:

```c
if (MsgBox(Text(L"Book a table for %d on %ls?", ui_value(form->guests), date), vcYesNo + vcQuestion, L"Booking") != vcYes)
    return;
```

[Text](reference/functions/text.md) fills in the blanks: `%d` stands for a whole number and `%ls` for a text.

## 5. Store the booking

```c
if (!AppendText(list_file(), line)) {
    MsgBox(ErrorText(), vcCritical);
    return;
}
```

[AppendText](reference/functions/appendtext.md) adds a line to a file and creates the file when needed. If that fails, [ErrorText](reference/functions/errortext.md) says why in the language of Windows.

## Try it yourself

- Add a **Phone** box that accepts only digits. Look for the property **Digits only**.
- Show the price in red for more than eight guests. Use [ui_color](reference/functions/ui_color.md).
- Ask for the phone number with [InputBox](reference/functions/inputbox.md) when it is missing.
