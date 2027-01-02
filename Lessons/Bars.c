#include "Main.ui.h"
#include "vc.h"
#include <stdlib.h>

/* Nobody knows before how many bars someone wants, so an array is not
   enough. malloc asks Windows for memory while the program runs. */
void draw_click(Main *form)
{
    int count = (int)Val(TextOf(form->text1));
    if (count < 1 || count > 300) return;

    int *bars = malloc(count * sizeof *bars);
    for (int i = 0; i < count; i++)
        bars[i] = RandomInt(10, 420);

    ui_draw_clear(form->picture1, 0xFFFFFF);
    double width = 640.0 / count;
    for (int i = 0; i < count; i++)
        ui_draw_box(form->picture1, i * width, 440 - bars[i], width - 1, bars[i], 0x3080E0);
}
