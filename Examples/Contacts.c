#include "Main.ui.h"

void save_click(Main *form)
{
    if (!ui_db_save(form->people))
        ui_message(ui_db_error(form->people));
}

void add_click(Main *form)
{
    if (!ui_db_new(form->people))
        ui_message(ui_db_error(form->people));
}

void cancel_click(Main *form)
{
    ui_db_move(form->people, 0);
}

void previous_click(Main *form)
{
    ui_db_move(form->people, -1);
}
