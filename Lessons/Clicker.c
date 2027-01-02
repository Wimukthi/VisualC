#include "Main.ui.h"
#include "vc.h"

/* One more click. The number lives in form->state, so it stays
   after the function has ended. Look at state.h. */
void count_click(Main *form)
{
    form->state.clicks = form->state.clicks + 1;
    ui_set_int(form->label1, form->state.clicks);
}

void reset_click(Main *form)
{
}
