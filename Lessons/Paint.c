#include "Main.ui.h"
#include "vc.h"

void form_load(Main *form)
{
    form->state.color = 0x3060E0;
    ui_draw_clear(form->picture1, 0xFFFFFF);
}

/* A Timer calls this a hundred times each second. */
void draw_tick(Main *form)
{
    int x = ui_mouse_x(form->picture1);
    int y = ui_mouse_y(form->picture1);

    if (ui_mouse_down())
        ui_draw_circle(form->picture1, x, y, 3, form->state.color);

    form->state.lastX = x;
    form->state.lastY = y;
}

void clear_click(Main *form)
{
}

void color_click(Main *form)
{
    int chosen = ShowColor(form->state.color);
    if (chosen >= 0) form->state.color = chosen;
}
