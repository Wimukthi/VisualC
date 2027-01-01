#define UNICODE
#include <windows.h>
#include <dwmapi.h>
#include <stdio.h>
#include <stddef.h>
enum { None, Label, Button, Edit, TextBox, CheckBox, Radio, ListBox, ComboBox, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, DriveListBox, DirListBox, FileListBox, Shape, Line, Data, OLE, ActiveX };
#define VISUALC_RUNTIME
#ifndef VC_HEADER
#define VC_HEADER "Main.ui.h"
#define VC_CLASS L"VisualCMain"
#endif
#include VC_HEADER
#ifdef IDE
#include "build.h"
#include "installed.inc"
int fixture_headers(PCWSTR dest) {
    return CreateDirectoryW(dest,NULL) && copy_inputs(L"native\\clang-c",dest,1);
}
void on_load(Main *);
void set_theme(Main *,int);
void startup_preferences(void);
void open_self(void);
int can_close(Main *);
void ide_layout(UINT,HFONT,COLORREF,COLORREF,COLORREF,COLORREF,COLORREF);
int ide_message(UINT,WPARAM,LPARAM);
int ide_key(MSG *);
int designer_test(void);
int advanced_test(void);
int semantic_test(void);
int integration_test(void);
int paint_test(void);
int visual_test(void);
int self_test(void);
int extension_test(int childMode);
void workspace_settings(int save);
#endif
#ifdef TEST_COUNTER
#include "Counter/test.c"
#endif

/* Each generated form has an independent runtime translation unit. */
static Main form;
static UINT dpi;
static HFONT normal, mono;
static HBRUSH surface, paper;
static COLORREF fg,bg,field,face,accent;
#ifndef VC_THEME
#define VC_THEME 0
#endif
static int theme=VC_THEME; /* Project default, independently of IDE preferences. */
/* The generated item table stores field offsets, not HWNDs. Resolve them
   against this form instance so the metadata itself stays read-only. */
static HWND control(const Item *i) {
    return *(HWND *)((char *)&form+i->offset);
}
static int px(int dip) { return MulDiv(dip,(int)dpi,96); }

#if !defined(VC_FORM) || VC_FORM==1
void ui_set_number(UiControl c, unsigned n) {
    wchar_t buf[32];
    swprintf_s(buf,32,L"%u",n);
    SetWindowTextW(c,buf);
}

void ui_text(UiControl c,const wchar_t *s) { SetWindowTextW(c,s); }
int ui_read(UiControl c,wchar_t *s,int n) { return GetWindowTextW(c,s,n); }
int ui_index(UiControl c) {
    wchar_t cls[32];
    GetClassNameW(c,cls,32);
    if (!_wcsicmp(cls,L"Button")) return (int)(INT_PTR)GetPropW(c,L"VCIndex");
    return (int)SendMessageW(c,!_wcsicmp(cls,L"ComboBox")?CB_GETCURSEL:LB_GETCURSEL,0,0);
}
int ui_checked(UiControl c) { return SendMessageW(c,BM_GETCHECK,0,0)==BST_CHECKED; }
void ui_message(const wchar_t *s) { MessageBoxW(GetActiveWindow(),s,TITLE,MB_OK); }

#endif
#include "controls.inc"
#include "theme.inc"
#ifdef VC_AX
void vc_ax_open(HWND,PCWSTR);
void vc_ax_close(HWND);
void vc_ax_notify(HWND,LONG);
#endif
#ifdef VC_DB
static int syncing;
void vc_db_field(HWND,HWND,PCWSTR,int,int);
void vc_db_open(HWND,PCWSTR);
void vc_db_close(HWND);
static void bind_controls(void) {
    syncing++;
    for (size_t i=0;i<_countof(items);i++) {
        const Item *a=&items[i];
        if (a->kind!=Data || wcsncmp(a->text,L"sqlite:",7)) continue;
        size_t len=wcslen(a->name);
        for (size_t j=0;j<_countof(items);j++) {
            const Item *b=&items[j];
            if (!wcsncmp(b->binding,a->name,len) && b->binding[len]=='.')
                vc_db_field(control(a),control(b),b->binding+len+1,b->kind==CheckBox,b->kind==Label);
        }
        vc_db_open(control(a),a->text+7);
    }
    syncing--;
}
#endif
#ifdef IDE
static void refresh(void) {
    if (form.state.loaded) ide_layout(dpi,normal,fg,bg,field,face,accent);
}
#endif
static void palette(HWND w) {
    HIGHCONTRASTW hc={sizeof hc};
    SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof hc,&hc,0);
    DWORD light=1,len=sizeof light;
    RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",RRF_RT_REG_DWORD,NULL,&light,&len);
    BOOL contrast=(hc.dwFlags&HCF_HIGHCONTRASTON)!=0;
    BOOL dark=!contrast && (theme==2 || (!theme && !light));
    darkMode=dark; highContrast=contrast;
    DwmSetWindowAttribute(w,DWMWA_USE_IMMERSIVE_DARK_MODE,&dark,sizeof dark);
    fg=dark?RGB(233,238,247):RGB(26,34,48);
    bg=dark?RGB(28,31,38):RGB(241,244,249);
    field=dark?RGB(18,21,27):RGB(255,255,255);
    face=dark?RGB(49,55,67):RGB(222,230,244);
    accent=dark?RGB(125,203,255):RGB(0,83,165);
    if (contrast) {
        fg=GetSysColor(COLOR_WINDOWTEXT);
        bg=field=face=GetSysColor(COLOR_WINDOW);
        accent=fg;
    }
    DeleteObject(surface); DeleteObject(paper);
    surface=CreateSolidBrush(bg); paper=CreateSolidBrush(field);
#ifdef IDE
    if(form.state.loaded) { theme_window(w); refresh(); }
#else
    for(size_t i=0;i<_countof(items);i++) if(items[i].kind) theme_child(control(&items[i]));
#endif
    RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME);
}

#ifdef IDE
void set_theme(Main *m,int choice) {
    theme=choice;
    palette(GetParent(m->source));
}
#endif
static HFONT font(PCWSTR name) {
    return CreateFontW(-px(16),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,name);
}
/* Always recompute from design coordinates and the current monitor DPI.
   Scaling a previously rounded rectangle would accumulate error each time
   a window moves between monitors. Reassign fonts before deleting old ones. */
static void layout(HWND w, UINT scale) {
    RECT r;
    GetClientRect(w,&r);
    HFONT old=normal, oldmono=mono;
    if (scale!=dpi || !normal) {
        dpi=scale;
        normal=font(L"Segoe UI"); mono=font(L"Consolas");
    }
    int dx=r.right-px(WIDTH_DIP), dy=r.bottom-px(HEIGHT_DIP);
    for (size_t j=0;j<_countof(items);j++) {
        const Item *i=&items[j];
        if (!i->kind) continue;
        HWND c=control(i);
        if (old!=normal) SendMessageW(c,WM_SETFONT,(WPARAM)(i->kind==Edit?mono:normal),FALSE);
#ifdef IDE
        if (i->kind==Edit) {
            if (old!=normal) SendMessageW(c,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(10),px(10)));
            continue;
        }
        SetWindowPos(c,NULL,px(i->x),px(i->y)+((i->flags&4)?dy:0),
            px(i->w)+((i->flags&1)?dx:0),px(i->h)+((i->flags&2)?dy:0),SWP_NOZORDER|SWP_NOACTIVATE);
#else
        MoveWindow(c,px(i->x),px(i->y)+((i->flags&4)?dy:0),
            px(i->w)+((i->flags&1)?dx:0),px((i->kind==ComboBox || i->kind==DriveListBox)?200:i->h)+((i->flags&2)?dy:0),TRUE);
        if (i->kind==Edit) SendMessageW(c,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(10),px(10)));
#endif
    }
    #ifdef IDE
    refresh();
    #endif
    if (old!=normal) { DeleteObject(old); DeleteObject(oldmono); }
#ifdef IDE
    InvalidateRect(form.status,NULL,FALSE);
#endif
    InvalidateRect(w,NULL,TRUE);
}
static void draw_button(DRAWITEMSTRUCT *d) {
    HDC dc=d->hDC;
    RECT r=d->rcItem;
    int saved=SaveDC(dc);
    FillRect(dc,&r,surface);
    SetDCBrushColor(dc,(d->itemState&ODS_SELECTED)?field:face);
    SetDCPenColor(dc,(d->itemState&ODS_FOCUS)?accent:fg);
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SelectObject(dc,GetStockObject(DC_PEN));
    RoundRect(dc,0,0,r.right,r.bottom,px(10),px(10));
    SelectObject(dc,normal);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,fg);
    wchar_t s[256];
    GetWindowTextW(d->hwndItem,s,256);
    DrawTextW(dc,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    if (d->itemState&ODS_FOCUS) { InflateRect(&r,-px(4),-px(4)); DrawFocusRect(dc,&r); }
    RestoreDC(dc,saved);
}
#ifdef IDE
static HICON ideIcons[2];
static void set_icons(HWND w,UINT scale) {
    for (int i=0;i<2;i++) {
        int n=GetSystemMetricsForDpi(i?SM_CXICON:SM_CXSMICON,scale);
        HICON next=LoadImageW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(101),IMAGE_ICON,n,n,0);
        if (!next) continue;
        SendMessageW(w,WM_SETICON,i?ICON_BIG:ICON_SMALL,(LPARAM)next);
        if (ideIcons[i]) DestroyIcon(ideIcons[i]);
        ideIcons[i]=next;
    }
}
#endif
/* Shared native window procedure for generated applications and the IDE.
   IDE-only branches delegate workspace commands to Main.c. Ordinary forms
   dispatch control notifications through their generated binding tables. */
static LRESULT CALLBACK events(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
#ifdef IDE
    if (form.state.loaded && ide_message(msg,wp,lp)) return 0;
#endif
    switch (msg) {
    case WM_CREATE:
        for (size_t j=0;j<_countof(items);j++) {
            const Item *i=&items[j];
            if (!i->kind) continue;
            DWORD style=WS_TABSTOP;
            PCWSTR cls=L"BUTTON";
            switch (i->kind) {
            case Label: cls=L"STATIC"; style=SS_CENTER|SS_CENTERIMAGE|SS_NOPREFIX|SS_NOTIFY; break;
            case Button: style|=BS_OWNERDRAW; break;
            case Radio: style|=BS_AUTORADIOBUTTON; if(!j || items[j-1].kind!=Radio) style|=WS_GROUP; break;
            case CheckBox: style|=BS_AUTOCHECKBOX; break;
            case ListBox: cls=L"LISTBOX"; style|=LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL; break;
            case ComboBox: cls=L"COMBOBOX"; style|=CBS_DROPDOWNLIST|WS_VSCROLL; break;
            case TextBox: cls=L"EDIT"; style|=ES_AUTOHSCROLL|WS_BORDER; break;
            case Edit:
#ifdef IDE
                LoadLibraryW(L"Msftedit.dll"); cls=L"RICHEDIT50W"; style|=WS_CLIPSIBLINGS;
#else
                cls=L"EDIT";
#endif
                style|=ES_MULTILINE|ES_WANTRETURN|ES_AUTOHSCROLL|ES_AUTOVSCROLL|WS_VSCROLL|WS_HSCROLL; break;
            default: control_style(i,&cls,&style); break;
            }
            if(j && items[j-1].kind==Radio && i->kind!=Radio) style|=WS_GROUP;
            HWND c=CreateWindowW(cls,
                i->text,WS_CHILD|(i->kind==Timer?0:WS_VISIBLE)|style,0,0,1,1,w,(HMENU)(100+j),GetModuleHandleW(NULL),NULL);
            if (!c) return -1;
            if (i->kind==ListBox || i->kind==ComboBox) {
                wchar_t buf[1024],*ctx=NULL;
                wcscpy_s(buf,1024,i->text);
                for (wchar_t *p=wcstok_s(buf,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx))
                    SendMessageW(c,i->kind==ListBox?LB_ADDSTRING:CB_ADDSTRING,0,(LPARAM)p);
                SendMessageW(c,i->kind==ListBox?LB_SETCURSEL:CB_SETCURSEL,0,0);
            }
            *(HWND *)((char *)&form+i->offset)=c;
            if (i->kind>ComboBox) init_extra(w,c,i,j);
        }
        palette(w); layout(w,GetDpiForWindow(w));
#ifdef VC_DB
        bind_controls();
#endif
#ifdef VC_AX
        for (size_t j=0;j<_countof(items);j++)
            if (items[j].kind==ActiveX) vc_ax_open(control(&items[j]),items[j].text);
#endif
#ifdef IDE
        on_load(&form); palette(w);
#endif
        return 0;
    case WM_TIMER: case WM_HSCROLL: case WM_VSCROLL:
        if (extra_event(w,msg,wp,lp)) return 0;
        break;
#ifdef VC_AX
    case WM_APP+71:
        for (size_t j=0;j<_countof(items);j++) {
            if (items[j].kind==ActiveX && control(&items[j])==(HWND)lp) {
                vc_ax_notify((HWND)lp,(LONG)wp);
                if (items[j].click) items[j].click(&form);
            }
        }
        return 0;
#endif
    case WM_COMMAND: {
        if(lp && (HIWORD(wp)==CBN_CLOSEUP || HIWORD(wp)==CBN_SELCHANGE)) InvalidateRect((HWND)lp,NULL,FALSE);
#ifdef VC_DB
        if (syncing) return 0;
#endif
        unsigned j=(lp?(unsigned)GetDlgCtrlID((HWND)lp):LOWORD(wp))-100u;
        if (j<_countof(items) && items[j].kind==Data && HIWORD(wp)==BN_CLICKED) {
#ifdef VC_DB
            if (!wcsncmp(items[j].text,L"sqlite:",7)) {
                syncing++;
                int moved=ui_db_move(control(&items[j]),1);
                syncing--;
                if (!moved) return 0;
            } else
#endif
            cycle_data(control(&items[j]),items[j].text,1);
        }
        if (j<_countof(items) && items[j].click && (HWND)lp==control(&items[j])) {
            int k=items[j].kind;
            int notification=(k==TextBox || k==Edit || k==OLE)?EN_CHANGE:
                (k==ListBox || k==DirListBox || k==FileListBox)?LBN_SELCHANGE:(k==ComboBox || k==DriveListBox)?CBN_SELCHANGE:BN_CLICKED;
            if (HIWORD(wp)==notification) items[j].click(&form);
        }
        return 0;
    }
    case WM_GETMINMAXINFO: {
        RECT r={0,0,px(WIDTH_DIP),px(HEIGHT_DIP)};
        AdjustWindowRectExForDpi(&r,WS_OVERLAPPEDWINDOW,FALSE,0,dpi);
        ((MINMAXINFO *)lp)->ptMinTrackSize=(POINT){r.right-r.left,r.bottom-r.top};
        return 0;
    }
    case WM_SIZE: if (wp!=SIZE_MINIMIZED && normal) layout(w,dpi); return 0;
    case WM_DPICHANGED: {
        RECT *r=(RECT *)lp;
#ifdef IDE
        set_icons(w,HIWORD(wp));
#endif
        layout(w,HIWORD(wp));
        SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    case WM_SETTINGCHANGE: case WM_THEMECHANGED: case WM_SYSCOLORCHANGE:
        if (surface) palette(w);
        break;
#ifdef IDE
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(w,&ps);
        if (surface) FillRect(dc,&ps.rcPaint,surface);
        EndPaint(w,&ps); return 0;
    }
#else
    case WM_ERASEBKGND: {
        RECT r; GetClientRect(w,&r); FillRect((HDC)wp,&r,surface); return 1;
    }
#endif
    case WM_CTLCOLORSCROLLBAR:
        SetBkColor((HDC)wp,bg); return (LRESULT)surface;
    case WM_CTLCOLORBTN: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp,fg); SetBkColor((HDC)wp,msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX?field:bg);
        return (LRESULT)(msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX?paper:surface);
    case WM_DRAWITEM: if (!draw_extra((DRAWITEMSTRUCT *)lp)) draw_button((DRAWITEMSTRUCT *)lp); return TRUE;
#ifdef IDE
    case WM_CLOSE: if (!can_close(&form)) return 0; workspace_settings(1); break;
#endif
#if defined(VC_FORM) && VC_FORM!=VC_START
    case WM_CLOSE: ShowWindow(w,SW_HIDE); return 0;
#endif
    case WM_DESTROY:
#ifdef IDE
        for (int i=0;i<2;i++) if (ideIcons[i]) {
            SendMessageW(w,WM_SETICON,i?ICON_BIG:ICON_SMALL,0);
            DestroyIcon(ideIcons[i]); ideIcons[i]=NULL;
        }
#endif
#ifdef VC_DB
        for (size_t j=0;j<_countof(items);j++) if (items[j].kind==Data) vc_db_close(control(&items[j]));
#endif
#ifdef VC_AX
        for (size_t j=0;j<_countof(items);j++) if (items[j].kind==ActiveX) vc_ax_close(control(&items[j]));
#endif
#if !defined(VC_FORM) || VC_FORM==VC_START
        PostQuitMessage(0);
#endif
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}

#ifdef VC_FORM
static HWND instanceWindow;
int VC_OPEN(int show) {
    if (!instanceWindow && !show) return 1;
    if (instanceWindow) {
        if (!show) PostMessageW(instanceWindow,WM_CLOSE,0,0);
        else { ShowWindow(instanceWindow,SW_RESTORE); SetForegroundWindow(instanceWindow); }
        return 1;
    }
    HINSTANCE instance=GetModuleHandleW(NULL);
#else
int WINAPI wWinMain(_In_ HINSTANCE instance,_In_opt_ HINSTANCE prev,_In_ PWSTR args,_In_ int show) {
    (void)prev; (void)args; (void)show;
#ifdef IDE
    wchar_t path[MAX_PATH];
    if (GetModuleFileNameW(NULL,path,MAX_PATH)>=MAX_PATH) return 8;
    for (int j=0;j<3;j++) {
        wchar_t *end=wcsrchr(path,L'\\');
        if (!end) return 8;
        *end=0;
    }
    /* The executable lives under build/<target>. An installed copy redirects
       writable sources and outputs to the user workspace before building. */
    if (!prepare_root(path,args)) {
        MessageBoxW(NULL,L"Unable to initialize the VisualC build directory. Check permissions and path length.",L"VisualC",MB_ICONERROR); return 8;
    }
    args[wcscspn(args,L" \t")]=0;
    if (!wcscmp(args,L"--next")) return build_project("next");
    if (!wcscmp(args,L"--verify")) return build_project("verify");
    if (!wcscmp(args,L"--counter")) return build_project("counter");
    if (!wcscmp(args,L"--test")) return build_project("test");
#endif
    OleInitialize(NULL);
#endif
    dpi=GetDpiForSystem();
    WNDCLASSW cls={0};
    cls.lpfnWndProc=events; cls.hInstance=instance;
    cls.hCursor=LoadCursorW(NULL,IDC_ARROW); cls.lpszClassName=VC_CLASS;
    if (!RegisterClassW(&cls)) return 0;
    RECT r={0,0,px(WIDTH_DIP),px(HEIGHT_DIP)};
    AdjustWindowRectExForDpi(&r,WS_OVERLAPPEDWINDOW,FALSE,0,dpi);
    HWND w=CreateWindowW(cls.lpszClassName,TITLE,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,instance,NULL);
    if (!w) return 0;
#ifdef IDE
    set_icons(w,GetDpiForWindow(w));
#else
    RECT work;
    if (SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0))
        SetWindowPos(w,NULL,work.left+MulDiv(max(0,work.right-work.left-r.right+r.left),START_X,100),
            work.top+MulDiv(max(0,work.bottom-work.top-r.bottom+r.top),START_Y,100),0,0,SWP_NOSIZE|SWP_NOZORDER);
#endif
#ifdef VC_FORM
    instanceWindow=w;
    ShowWindow(w,SW_SHOWNORMAL); return 1;
}
#if VC_FORM==VC_START
int WINAPI wWinMain(_In_ HINSTANCE instance,_In_opt_ HINSTANCE prev,_In_ PWSTR args,_In_ int show) {
    (void)instance; (void)prev; (void)args; (void)show;
    OleInitialize(NULL);
    if (!ui_show(VC_START)) return 2;
    MSG msg; int result;
    while ((result=GetMessageW(&msg,NULL,0,0))>0) {
        HWND root=GetAncestor(msg.hwnd,GA_ROOT);
        if (!root || !IsDialogMessageW(root,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    OleUninitialize();
    return result<0?3:0;
}
#endif
#else
#ifdef TEST_COUNTER
    return test_counter(&form);
#else
#ifdef IDE
    if (!wcscmp(args,L"--extension-test")) return extension_test(0);
    if (!wcscmp(args,L"--extension-child")) return extension_test(1);
    if (!wcscmp(args,L"--self-test")) return self_test();
    if (!wcscmp(args,L"--visual-test")) return visual_test();
    if (!wcscmp(args,L"--paint-test")) return paint_test();
    if (!wcscmp(args,L"--integration-test")) return integration_test();
    if (!wcscmp(args,L"--semantic-test")) return semantic_test();
    if (!wcscmp(args,L"--advanced-test")) return advanced_test();
    if (!wcscmp(args,L"--designer-test")) return designer_test();
    if (!wcscmp(args,L"--check-ui")) {
        if (!SendMessageW(w,WM_GETICON,ICON_SMALL,0) || !SendMessageW(w,WM_GETICON,ICON_BIG,0)) return 14;
        if (!form.state.loaded || !GetWindowTextLengthW(form.source) ||
            !AreDpiAwarenessContextsEqual(GetWindowDpiAwarenessContext(w),
                DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) return 10;
        HIGHCONTRASTW hc={sizeof hc};
        SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof hc,&hc,0);
        for (int j=1;j<=3;j++) {
            set_theme(&form,j%3);
            if (theme!=j%3) return 11;
            if (!(hc.dwFlags&HCF_HIGHCONTRASTON) && j<3 &&
                (GetRValue(bg)<128)!=(j==2)) return 12;
        }
        const UINT scales[]={96,120,144,192,96};
        for (size_t j=0;j<_countof(scales);j++) {
            UINT d=scales[j];
            RECT pos={0,0,MulDiv(WIDTH_DIP,d,96),MulDiv(HEIGHT_DIP,d,96)};
            AdjustWindowRectExForDpi(&pos,WS_OVERLAPPEDWINDOW,FALSE,0,d);
            SendMessageW(w,WM_DPICHANGED,MAKEWPARAM(d,d),(LPARAM)&pos);
            RECT b;
            GetWindowRect(form.status,&b);
            LOGFONTW lf;
            if (!GetObjectW(normal,sizeof lf,&lf) || lf.lfHeight!=-MulDiv(16,d,96) ||
                b.bottom-b.top!=MulDiv(28,d,96)) return 13;
        }
        return 0;
    }
#endif
    #ifdef IDE
    startup_preferences();
    workspace_settings(0);
    if(!wcscmp(args,L"--self")) open_self();
    ShowWindow(w,show==SW_SHOWNORMAL?SW_SHOWMAXIMIZED:show);
    #else
    ShowWindow(w,show);
    #endif
    MSG m;
    int status;
    while ((status=GetMessageW(&m,NULL,0,0))>0) {
        #ifdef IDE
        if (ide_key(&m)) continue;
        #endif
        if (!IsDialogMessageW(w,&m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    return status<0?3:0;
#endif
}
#endif


