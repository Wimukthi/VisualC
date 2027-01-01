#include "Main.ui.h"
#include "vb.h"

/* Bookings are stored beside the program, one line for each. */
static String list_file(void)
{
    return Concat(AppPath(), L"\\bookings.txt");
}

static void show_price(Main *form)
{
    int guests = ui_value(form->guests);
    ui_set_int(form->count, guests);
    ui_text(form->price, Concat(L"Deposit  ", Format(guests * 7.5, L"#,##0.00")));
}

void form_load(Main *form)
{
    /* Remember the name from the last visit. */
    ui_text(form->name, GetSetting(L"Booking", L"Guest", L"Name"));
    ui_text(form->date, Format(DateAdd(L"d", 1, Today()), L"yyyy-mm-dd"));
    show_price(form);
}

void name_leave(Main *form)
{
    ui_text(form->name, StrConv(Trim(TextOf(form->name)), vbProperCase));
}

void date_change(Main *form)
{
    String text = TextOf(form->date);
    int days;
    if (!IsDate(text)) {
        ui_text(form->weekday, L"Enter a date");
        return;
    }
    days = DateDiff(L"d", Today(), DateValue(text));
    ui_text(form->weekday, Text(L"%ls, %ls", WeekdayName(Weekday(DateValue(text))),
        days == 0 ? L"today" : days == 1 ? L"tomorrow" : days < 0 ? L"already over" : Text(L"in %d days", days)));
}

void guests_change(Main *form)
{
    show_price(form);
}

void clear_click(Main *form)
{
    ui_text(form->name, L"");
    ui_text(form->wishes, L"");
    ui_select(form->seating, -1);
    ui_check(form->birthday, False);
    ui_focus(form->name);
}

void book_click(Main *form)
{
    String name = Trim(TextOf(form->name)), seat = ItemOf(form->seating, ui_index(form->seating)), date, line;
    if (!Len(name) || !IsDate(TextOf(form->date)) || !Len(seat)) {
        MsgBox(L"Please enter your name, a date and where you would like to sit.", vbExclamation);
        return;
    }
    date = Format(DateValue(TextOf(form->date)), L"Long Date");
    if (MsgBox(Text(L"Book a table for %d on %ls?", ui_value(form->guests), date), vbYesNo + vbQuestion, L"Booking") != vbYes)
        return;
    line = Concat(date, vbTab, name, vbTab, CStr(ui_value(form->guests)), vbTab, seat,
        ui_checked(form->birthday) ? L", birthday" : L"", vbCrLf);
    if (!AppendText(list_file(), line)) {
        MsgBox(ErrorText(), vbCritical);
        return;
    }
    SaveSetting(L"Booking", L"Guest", L"Name", name);
    form->state.booked++;
    MsgBox(Text(L"See you soon, %ls!", Split(name, L" ")[0]), vbInformation);
}

void list_click(Main *form)
{
    (void)form;
    if (FileExists(list_file())) Launch(list_file());
    else MsgBox(L"There are no bookings yet.", vbInformation);
}

void cancel_click(Main *form)
{
    (void)form;
    ui_close(1);
}

void form_close(Main *form)
{
    if (Len(TextOf(form->wishes)) && !form->state.booked &&
        MsgBox(L"Leave without booking?", vbYesNo + vbQuestion) == vbNo) ui_cancel();
}
