#include <windows.h>
#include "Main.ui.h"
static int test_counter(Main *form)
{
    wchar_t text[32];
    SendMessageW(form->add, BM_CLICK, 0, 0);
    SendMessageW(form->add, BM_CLICK, 0, 0);
    GetWindowTextW(form->total, text, 32);
    if (form->state.count != 2 || wcscmp(text, L"2")) return 4;
    SendMessageW(form->reset, BM_CLICK, 0, 0);
    GetWindowTextW(form->total, text, 32);
    if (form->state.count || wcscmp(text, L"0")) return 5;
    return 0;
}
