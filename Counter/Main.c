#include "Main.ui.h"

void add_click(Main *form)
{
    form->state.count++;
    ui_set_number(form->total, form->state.count);
}

void reset_click(Main *form)
{
    form->state.count = 0;
    ui_set_number(form->total, 0);
}
