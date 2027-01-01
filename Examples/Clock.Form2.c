#include "Main.ui.h"

void level_change(Main *form)
{
    unsigned level = (unsigned)ui_value(form->level);
    ui_set_number(form->value, level);
}

void close_click(Main *form)
{
    (void)form;
    ui_close(2);
}
