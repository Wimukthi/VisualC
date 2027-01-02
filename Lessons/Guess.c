#include "Main.ui.h"
#include "vc.h"

/* Before the window appears, the computer picks a number. */
void form_load(Main *form)
{
    form->state.secret = RandomInt(1, 100);
}

void guess_click(Main *form)
{
    int guess = (int)Val(TextOf(form->text1));

    if (guess == form->state.secret)
        ui_text(form->label1, L"Yes! That is it!");
    else
        ui_text(form->label1, L"No. Try again.");

    ui_focus(form->text1);
}
