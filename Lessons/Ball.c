#include "Main.ui.h"
#include "vc.h"

void form_load(Main *form)
{
    form->state.x = 60;
    form->state.y = 60;
    form->state.speedX = 5;
    form->state.speedY = 3;
}

/* One moment of the film: move the ball a little, then draw it. */
void move_tick(Main *form)
{
    form->state.x += form->state.speedX;
    form->state.y += form->state.speedY;

    if (form->state.y < 20 || form->state.y > 420)
        form->state.speedY = -form->state.speedY;

    ui_draw_clear(form->picture1, 0x101828);
    ui_draw_circle(form->picture1, form->state.x, form->state.y, 20, 0xFF6040);
}
