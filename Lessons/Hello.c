#include "Main.ui.h"
#include "vc.h"

/* This runs each time someone clicks the button. */
void hello_click(Main *form)
{
    ui_text(form->label1, L"Hello, world!");
}
