#include "Main.ui.h"

void clock_tick(Main *form)
{
    ui_set_number(form->elapsed, ++form->state.seconds);
}

void details_click(Main *form)
{
    (void)form;
    ui_show(2);
}

void reset_click(Main *form)
{
    form->state.seconds = 0;
    ui_set_number(form->elapsed, 0);
}
