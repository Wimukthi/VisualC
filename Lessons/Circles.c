#include "Main.ui.h"
#include "vc.h"

void draw_click(Main *form)
{
    ui_draw_clear(form->picture1, 0x101828);

    /* i counts 0, 1, 2 and so on, as long as it is below 10. */
    for (int i = 0; i < 10; i++)
        ui_draw_circle(form->picture1, 24 + i * 48, 160, 20, 0xFFD040);
}
