#include "Main.ui.h"
#include "vc.h"

#define FLAKES 50

/* An array is many variables with one name: x[0], x[1], x[2] ... */
static double x[FLAKES], y[FLAKES];

void form_load(Main *form)
{
    (void)form;
    for (int i = 0; i <= FLAKES; i++) {
        x[i] = RandomInt(0, 640);
        y[i] = RandomInt(0, 440);
    }
}

void snow_tick(Main *form)
{
    ui_draw_clear(form->picture1, 0x102040);
    for (int i = 0; i < FLAKES; i++) {
        y[i] += 2;
        if (y[i] > 440) y[i] = 0;
        ui_draw_circle(form->picture1, x[i], y[i], 3, 0xFFFFFF);
    }
}
