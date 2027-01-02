/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* What the built-in functions expect from a form, for programs without one. */
#define UNICODE
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <stdlib.h>
#include <wchar.h>
void (*vc_idle)(void);
int vc_key_event(HWND root,const MSG *m) { (void)root; (void)m; return 0; }
#include "box.inc"
