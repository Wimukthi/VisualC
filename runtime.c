/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
#define UNICODE
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <wincodec.h>
#include <dwmapi.h>
#include <stdio.h>
#include <commctrl.h>
#include <stddef.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
enum { None, Label, Button, Edit, TextBox, CheckBox, Radio, ListBox, ComboBox, Frame, PictureBox, Image, HScrollBar, VScrollBar, Timer, DriveListBox, DirListBox, FileListBox, Shape, Line, Data, OLE, ActiveX,
    TabControl, ProgressBar, Slider, NumberBox, DatePicker, Calendar, ListView, TreeView, RichTextBox, LinkLabel, StatusBar };
#define VISUALC_RUNTIME
#ifndef VC_HEADER
#define VC_HEADER "Main.ui.h"
#define VC_CLASS L"VisualCMain"
#endif
#include VC_HEADER
#include "widgets.h"
#ifdef IDE
#include "build.h"
#include "installed.inc"
int fixture_headers(PCWSTR dest) {
    return CreateDirectoryW(dest,NULL) && copy_inputs(L"native\\clang-c",dest,1);
}
void on_load(Main *);
void set_theme(Main *,int);
void startup_preferences(void);
void open_named(const wchar_t *);
void open_self(void);
int can_close(Main *);
void ide_layout(UINT,HFONT,COLORREF,COLORREF,COLORREF,COLORREF,COLORREF);
int ide_message(UINT,WPARAM,LPARAM);
void ide_paint(HDC);
int ide_key(MSG *);
int designer_test(void);
int advanced_test(void);
int semantic_test(void);
int integration_test(void);
int paint_test(void);
int workspace_test(void);
int code_test(void);
int visual_test(void);
int project_test(void);
int feature_test(void);
int self_test(void);
int extension_test(int childMode);
void workspace_settings(int save);
void leave_workspace(void);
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
static BOOL darkMode,highContrast;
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
/* Optional settings from the property line below a control. */
enum {
    P_DISABLED=1, P_HIDDEN=2, P_READONLY=4, P_BOLD=8, P_ITALIC=16, P_UNDERLINE=32, P_STRIKE=64, P_SKIP=128,
    P_PASSWORD=256, P_DIGITS=512, P_SELECT=1024, P_WRAP=2048, P_CHECKED=4096, P_SORTED=8192, P_MANY=16384,
    P_EDITABLE=32768, P_DEFAULT=65536, P_CANCEL=131072, P_SHOW=262144, P_BUSY=524288, P_PLAIN=1048576, P_DOTS=2097152, P_FONT=P_BOLD|P_ITALIC|P_UNDERLINE|P_STRIKE
};
#ifndef VC_FONT
#define VC_FONT L"Segoe UI"
#endif
#ifndef VC_FONT_SIZE
#define VC_FONT_SIZE 16
#endif
static HFONT fonts[_countof(items)];
/* A control without its own color follows the theme. Colors are stored
   with one added, so zero can mean "not set". */
static COLORREF stored(int rgb) { rgb--; return RGB(rgb>>16&255,rgb>>8&255,rgb&255); }
static COLORREF readable(COLORREF behind) {
    return GetRValue(behind)*3+GetGValue(behind)*6+GetBValue(behind)>1400?RGB(26,34,48):RGB(240,244,250);
}
static COLORREF back_of(HWND c,COLORREF usual) {
    int rgb=highContrast?0:(int)(INT_PTR)GetPropW(c,L"VCBack");
    return rgb?stored(rgb):usual;
}
static COLORREF ink_of(HWND c,COLORREF usual) {
    int rgb=(int)(INT_PTR)GetPropW(c,L"VCColor");
    if(!highContrast && GetPropW(c,L"VCBack")) usual=readable(back_of(c,0));
    if(!IsWindowEnabled(c)) return RGB((GetRValue(fg)+GetRValue(bg))/2,(GetGValue(fg)+GetGValue(bg))/2,(GetBValue(fg)+GetBValue(bg))/2);
    return rgb?stored(rgb):usual;
}
#ifdef VC_NOBAR
#define FORM_FRAME (WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX)
#elif defined(VC_FIXED)
#define FORM_FRAME (WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX)
#else
#define FORM_FRAME WS_OVERLAPPEDWINDOW
#endif
#ifdef VC_NOMIN
#define WITHOUT_MIN WS_MINIMIZEBOX
#else
#define WITHOUT_MIN 0
#endif
#ifdef VC_NOMAX
#define WITHOUT_MAX WS_MAXIMIZEBOX
#else
#define WITHOUT_MAX 0
#endif
#define FORM_STYLE (FORM_FRAME&~(WITHOUT_MIN|WITHOUT_MAX))
#ifdef VC_MENU
#define HAS_MENU TRUE
#else
#define HAS_MENU FALSE
#endif
/* Shared by the form event handlers of every form in the application. */
#if !defined(VC_FORM) || VC_FORM==1
int vc_key,vc_cancelled;
/* vc.c frees its temporary text here, once an event has finished. */
void (*vc_idle)(void);
int ui_key(void) { return vc_key; }
void ui_cancel(void) { vc_cancelled=1; }
/* The message loop offers each key press to the form before its controls. */
int vc_key_event(HWND root,const MSG *m) {
    static UINT message;
    if(!message) message=RegisterWindowMessageW(L"VisualC.Key");
    return (m->message==WM_KEYDOWN || m->message==WM_SYSKEYDOWN) &&
        SendMessageW(root,message,m->wParam,0)==1;
}
#else
extern int vc_key,vc_cancelled;
extern void (*vc_idle)(void);
int vc_key_event(HWND,const MSG *);
#endif

#if !defined(VC_FORM) || VC_FORM==1
void ui_set_number(UiControl c, unsigned n) {
    wchar_t buf[32];
    swprintf_s(buf,32,L"%u",n);
    SetWindowTextW(c,buf);
}

void ui_text(UiControl c,const wchar_t *s) { SetWindowTextW(c,s); }
int ui_read(UiControl c,wchar_t *s,int n) { return GetWindowTextW(c,s,n); }
void ui_set_int(UiControl c,int n) {
    wchar_t buf[32]; swprintf_s(buf,32,L"%d",n); SetWindowTextW(c,buf);
}
int ui_get_int(UiControl c,int *out) {
    wchar_t buf[64],*end; GetWindowTextW(c,buf,64);
    errno=0; long n=wcstol(buf,&end,10);
    if(end==buf || errno || end[wcsspn(end,L" \t")]) return 0;
    *out=(int)n; return 1;
}
void ui_check(UiControl c,int on) { SendMessageW(c,BM_SETCHECK,on?BST_CHECKED:BST_UNCHECKED,0); }
void ui_enable(UiControl c,int on) { EnableWindow(c,on); InvalidateRect(c,NULL,TRUE); }
/* The form decides about controls on the page of a tab control. */
void ui_visible(UiControl c,int on) {
    if(on) RemovePropW(c,L"VCHidden"); else SetPropW(c,L"VCHidden",(HANDLE)1);
#ifndef IDE
    if(SendMessageW(GetParent(c),VCM_PAGES,0,(LPARAM)c)) return;
#endif
    ShowWindow(c,on?SW_SHOWNA:SW_HIDE);
}
void ui_focus(UiControl c) { SetFocus(c); }
/* List helpers accept every control with items. The newer ones answer the
   messages of a list box. */
static int has_items(PCWSTR cls) {
    return !_wcsicmp(cls,L"ListBox") || !_wcsicmp(cls,L"VisualC.Widget") || !_wcsicmp(cls,WC_LISTVIEWW) || !_wcsicmp(cls,WC_TREEVIEWW);
}
static int list_call(HWND c,UINT list,UINT combo,WPARAM wp,LPARAM lp) {
    wchar_t cls[32]; GetClassNameW(c,cls,32);
    if(!_wcsicmp(cls,L"ComboBox")) return (int)SendMessageW(c,combo,wp,lp);
    return has_items(cls)?(int)SendMessageW(c,list,wp,lp):-1;
}
static int many(HWND c) {
    wchar_t cls[32]; GetClassNameW(c,cls,32);
    if(!_wcsicmp(cls,WC_LISTVIEWW)) return !(GetWindowLongPtrW(c,GWL_STYLE)&LVS_SINGLESEL);
    return !_wcsicmp(cls,L"ListBox") && (GetWindowLongPtrW(c,GWL_STYLE)&(LBS_EXTENDEDSEL|LBS_MULTIPLESEL));
}
int ui_select(UiControl c,int i) {
    if(many(c)) {
        SendMessageW(c,LB_SETSEL,FALSE,-1);
        return i<0 || SendMessageW(c,LB_SETSEL,TRUE,i)>=0;
    }
    return list_call(c,LB_SETCURSEL,CB_SETCURSEL,(WPARAM)i,0)>=0 || i<0;
}
int ui_add(UiControl c,const wchar_t *s) { return list_call(c,LB_ADDSTRING,CB_ADDSTRING,0,(LPARAM)s); }
int ui_remove(UiControl c,int i) { return list_call(c,LB_DELETESTRING,CB_DELETESTRING,(WPARAM)i,0)>=0; }
void ui_clear(UiControl c) { list_call(c,LB_RESETCONTENT,CB_RESETCONTENT,0,0); }
int ui_count(UiControl c) { return max(0,list_call(c,LB_GETCOUNT,CB_GETCOUNT,0,0)); }
int ui_item(UiControl c,int i,wchar_t *s,int n) {
    if(n<1) return 0;
    *s=0;
    int len=list_call(c,LB_GETTEXTLEN,CB_GETLBTEXTLEN,(WPARAM)i,0);
    wchar_t *all=len<0?NULL:malloc(((size_t)len+1)*sizeof *all);
    if(!all) return 0;
    list_call(c,LB_GETTEXT,CB_GETLBTEXT,(WPARAM)i,(LPARAM)all);
    lstrcpynW(s,all,n); free(all); return 1;
}
int vc_box(HWND,PCWSTR,PCWSTR,UINT,PCWSTR,wchar_t **);
int ui_ask(const wchar_t *s) { return vc_box(GetActiveWindow(),s,TITLE,MB_YESNO|MB_ICONQUESTION,NULL,NULL)==IDYES; }
/* Filters use bars, for example L"Text files|*.txt|All files|*.*". */
static int pick_file(wchar_t *path,int n,const wchar_t *filter,int save) {
    wchar_t parts[512]={0};
    if(n<2) return 0;
    lstrcpynW(parts,filter?filter:L"All files|*.*",510);
    for(wchar_t *p=parts;*p;p++) if(*p=='|') *p=0;
    OPENFILENAMEW dialog={sizeof dialog};
    dialog.hwndOwner=GetActiveWindow(); dialog.lpstrFilter=parts;
    dialog.lpstrFile=path; dialog.nMaxFile=(DWORD)n;
    dialog.Flags=OFN_NOCHANGEDIR|OFN_HIDEREADONLY|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    /* Take the default extension from the first pattern, when it has one. */
    wchar_t *ext=parts+wcslen(parts)+1,name[16]={0};
    if(!wcsncmp(ext,L"*.",2) && ext[2]!='*') {
        lstrcpynW(name,ext+2,16); name[wcscspn(name,L";")]=0; dialog.lpstrDefExt=name;
    }
    return (save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog))!=0;
}
int ui_open_file(wchar_t *path,int n,const wchar_t *filter) { *path=0; return pick_file(path,n,filter,0); }
int ui_save_file(wchar_t *path,int n,const wchar_t *filter) { return pick_file(path,n,filter,1); }
int ui_index(UiControl c) {
    wchar_t cls[32];
    GetClassNameW(c,cls,32);
    if (!_wcsicmp(cls,L"Button")) return (int)(INT_PTR)GetPropW(c,L"VCIndex");
    return (int)SendMessageW(c,!_wcsicmp(cls,L"ComboBox")?CB_GETCURSEL:LB_GETCURSEL,0,0);
}
/* Changes one item, or one cell of a list view. */
int ui_set_cell(UiControl c,int row,int column,const wchar_t *s) {
    wchar_t cls[32]; GetClassNameW(c,cls,32); int combo=!_wcsicmp(cls,L"ComboBox");
    if(combo || !_wcsicmp(cls,L"ListBox")) {
        int at=ui_index(c); if(column || row<0 || row>=ui_count(c)) return 0;
        ui_remove(c,row); int ok=SendMessageW(c,combo?CB_INSERTSTRING:LB_INSERTSTRING,(WPARAM)row,(LPARAM)s)>=0;
        if(at==row) ui_select(c,at);
        return ok;
    }
    Cell cell={row,column,0,NULL,s}; return has_items(cls) && SendMessageW(c,VCM_SETCELL,0,(LPARAM)&cell);
}
int ui_cell(UiControl c,int row,int column,wchar_t *s,int n) {
    wchar_t cls[32]; GetClassNameW(c,cls,32); if(n<1) return 0;
    *s=0; if(!_wcsicmp(cls,L"ComboBox") || !_wcsicmp(cls,L"ListBox")) return !column && ui_item(c,row,s,n);
    Cell cell={row,column,n,s,NULL}; return has_items(cls) && SendMessageW(c,VCM_GETCELL,0,(LPARAM)&cell);
}
int ui_add_child(UiControl c,int parent,const wchar_t *s) { return (int)SendMessageW(c,VCM_ADDCHILD,(WPARAM)parent,(LPARAM)s); }
void ui_expand(UiControl c,int i,int on) { SendMessageW(c,VCM_EXPAND,(WPARAM)i,on); }
double ui_date(UiControl c) { return (double)(int)SendMessageW(c,VCM_GETDATE,0,0); }
void ui_set_date(UiControl c,double date) { SendMessageW(c,VCM_SETDATE,0,(LPARAM)(int)(date<0?date-.999999:date)); }
int ui_rich_load(UiControl c,const wchar_t *path) { return SendMessageW(c,VCM_RICHLOAD,0,(LPARAM)path)!=0; }
int ui_rich_save(UiControl c,const wchar_t *path) { return SendMessageW(c,VCM_RICHSAVE,0,(LPARAM)path)!=0; }
int ui_rich_format(UiControl c,const wchar_t *format) { return SendMessageW(c,VCM_RICHFORMAT,0,(LPARAM)format)!=0; }
int ui_selected(UiControl c,int i) { return many(c)?SendMessageW(c,LB_GETSEL,(WPARAM)i,0)>0:i>=0 && ui_index(c)==i; }
/* Colors are 0xRRGGBB. A negative value follows the theme again. */
static void tint(HWND c,PCWSTR name,int rgb) {
    if(rgb<0) RemovePropW(c,name); else SetPropW(c,name,(HANDLE)(INT_PTR)((rgb&0xffffff)+1));
    InvalidateRect(c,NULL,TRUE);
}
void ui_color(UiControl c,int rgb) { tint(c,L"VCColor",rgb); }
void ui_back(UiControl c,int rgb) { tint(c,L"VCBack",rgb); }
const wchar_t *ui_tag(UiControl c) { PCWSTR s=GetPropW(c,L"VCTag"); return s?s:L""; }
void ui_range(UiControl c,int low,int high) { SendMessageW(c,SBM_SETRANGEREDRAW,(WPARAM)low,max(low,high)); }
int ui_checked(UiControl c) { return SendMessageW(c,BM_GETCHECK,0,0)==BST_CHECKED; }
void ui_message(const wchar_t *s) { vc_box(GetActiveWindow(),s,TITLE,MB_OK,NULL,NULL); }

#endif
#include "smooth.inc"
#include "controls.inc"
#include "draw.inc"
#include "theme.inc"
#if !defined(VC_FORM) || VC_FORM==1
#include "box.inc"
#else
extern int vc_look;
#endif
enum { MENU_ID=5000 };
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
#if defined(VC_MENU) || defined(IDE)
static void theme_popups(void);
#endif
static void palette(HWND w) {
    HIGHCONTRASTW hc={sizeof hc};
    SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof hc,&hc,0);
    DWORD light=1,len=sizeof light;
    RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",RRF_RT_REG_DWORD,NULL,&light,&len);
    BOOL contrast=(hc.dwFlags&HCF_HIGHCONTRASTON)!=0;
    BOOL dark=!contrast && (theme==2 || (!theme && !light));
    darkMode=dark; highContrast=contrast; vc_look=contrast?2:dark;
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
#ifdef VC_BACK
    else { bg=stored(VC_BACK); fg=readable(bg); }
#endif
#ifdef VC_INK
    if(!contrast) fg=stored(VC_INK);
#endif
    DeleteObject(surface); DeleteObject(paper);
    surface=CreateSolidBrush(bg); paper=CreateSolidBrush(field);
#if defined(VC_MENU) || defined(IDE)
    theme_popups();
#endif
#ifdef IDE
    if(form.state.loaded) { theme_window(w); refresh(); }
#else
    for(size_t i=0;i<_countof(items);i++) if(items[i].kind) {
#ifdef VC_WIDGETS
        if(items[i].kind>=TabControl) { Look look={fg,bg,field,face,accent,dark,contrast}; vc_widget_look(control(&items[i]),&look); continue; }
#endif
        theme_child(control(&items[i]));
    }
#endif
    RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME);
}

#ifdef IDE
void set_theme(Main *m,int choice) {
    theme=choice;
    palette(GetParent(m->source));
}
#endif
static HFONT font(PCWSTR name,int size,int style) {
    return CreateFontW(-px(size),0,0,0,style&P_BOLD?FW_BOLD:FW_NORMAL,!!(style&P_ITALIC),!!(style&P_UNDERLINE),!!(style&P_STRIKE),DEFAULT_CHARSET,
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
        normal=font(VC_FONT,VC_FONT_SIZE,0); mono=font(L"Consolas",16,0);
    }
    int dx=r.right-px(WIDTH_DIP), dy=r.bottom-px(HEIGHT_DIP);
    for (size_t j=0;j<_countof(items);j++) {
        const Item *i=&items[j];
        if (!i->kind) continue;
        HWND c=control(i);
        if (old!=normal) {
            HFONT prior=fonts[j];
            if(i->font || i->face || (i->style&P_FONT))
                fonts[j]=font(i->face?i->face:i->kind==Edit?L"Consolas":VC_FONT,i->font?i->font:i->kind==Edit?16:VC_FONT_SIZE,i->style);
            SendMessageW(c,WM_SETFONT,(WPARAM)(fonts[j]?fonts[j]:i->kind==Edit?mono:normal),FALSE);
            if(prior) DeleteObject(prior);
        }
#ifdef IDE
        if (i->kind==Edit) {
            if (old!=normal) SendMessageW(c,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(10),px(10)));
            continue;
        }
        SetWindowPos(c,NULL,px(i->x)+((i->flags&8)?dx:0),px(i->y)+((i->flags&4)?dy:0),
            px(i->w)+((i->flags&1)?dx:0),px(i->h)+((i->flags&2)?dy:0),SWP_NOZORDER|SWP_NOACTIVATE);
#else
        MoveWindow(c,px(i->x)+((i->flags&8)?dx:0),px(i->y)+((i->flags&4)?dy:0),
            px(i->w)+((i->flags&1)?dx:0),px((i->kind==ComboBox || i->kind==DriveListBox)?200:i->h)+((i->flags&2)?dy:0),TRUE);
        if (i->kind==Edit) SendMessageW(c,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(10),px(10)));
        /* The closed list is as tall as it was drawn. */
        if (i->kind==ComboBox || i->kind==DriveListBox) SendMessageW(c,CB_SETITEMHEIGHT,(WPARAM)-1,max(px(14),px(i->h)-px(6)));
        if (i->kind==DriveListBox && !(i->style&P_PLAIN)) SendMessageW(c,CB_SETITEMHEIGHT,0,px(26));
        if (i->line) SendMessageW(c,i->kind==ComboBox || i->kind==DriveListBox?CB_SETITEMHEIGHT:LB_SETITEMHEIGHT,0,px(i->line));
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
    const Item *item=d->CtlID>=100 && d->CtlID-100<_countof(items)?items+d->CtlID-100:NULL;
    int disabled=(d->itemState&ODS_DISABLED)!=0;
    COLORREF text=ink_of(d->hwndItem,fg);
    smooth_round(dc,0,0,r.right,r.bottom,px(10),(d->itemState&ODS_SELECTED)?field:back_of(d->hwndItem,face),
        (d->itemState&ODS_FOCUS) || (item && (item->style&P_DEFAULT))?accent:disabled?text:fg,1);
    HFONT own=(HFONT)SendMessageW(d->hwndItem,WM_GETFONT,0,0);
    SelectObject(dc,own?own:normal);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,highContrast && disabled?GetSysColor(COLOR_GRAYTEXT):text);
    wchar_t s[256];
    GetWindowTextW(d->hwndItem,s,256);
    int align=item?item->align:0;
    if(align==1 || align==3) InflateRect(&r,-px(10),0);
    HBITMAP picture=GetPropW(d->hwndItem,L"VCImage");
    if(picture) {
        /* The picture stands beside the words, and both move as one. */
        BITMAP bm; GetObjectW(picture,sizeof bm,&bm); SIZE words={0}; if(*s) GetTextExtentPoint32W(dc,s,(int)wcslen(s),&words);
        int high=max(1,min(px(bm.bmHeight),r.bottom-r.top-px(10))),wide=max(1,MulDiv(high,bm.bmWidth,bm.bmHeight)),room=r.right-r.left-px(8);
        if(wide>room) { wide=max(1,room); high=max(1,MulDiv(wide,bm.bmHeight,bm.bmWidth)); }
        int gap=*s?px(8):0,all=wide+gap+words.cx,x=align==1?r.left:align==3?r.right-all:r.left+(r.right-r.left-all)/2; x=max(x,r.left+px(4));
        HDC mem=CreateCompatibleDC(dc); HGDIOBJ old=SelectObject(mem,picture); SetStretchBltMode(dc,HALFTONE);
        AlphaBlend(dc,x,(r.top+r.bottom-high)/2,wide,high,mem,0,0,bm.bmWidth,bm.bmHeight,(BLENDFUNCTION){AC_SRC_OVER,0,(BYTE)(disabled?110:255),AC_SRC_ALPHA});
        SelectObject(mem,old); DeleteDC(mem); r.left=x+wide+gap; align=1;
    }
    DrawTextW(dc,s,-1,&r,(align==1?DT_LEFT:align==3?DT_RIGHT:DT_CENTER)|DT_VCENTER|DT_SINGLELINE);
    r=d->rcItem;
    if (d->itemState&ODS_FOCUS) { InflateRect(&r,-px(4),-px(4)); DrawFocusRect(dc,&r); }
    RestoreDC(dc,saved);
}
#ifdef VC_ICON
static void form_icon(HWND w,UINT scale) {
    static HICON icons[2];
    for(int i=0;i<2;i++) {
        int n=GetSystemMetricsForDpi(i?SM_CXICON:SM_CXSMICON,scale);
        HICON next=LoadImageW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(VC_FORM==VC_START?1:10+VC_ICON),IMAGE_ICON,n,n,0); if(!next) continue;
        SendMessageW(w,WM_SETICON,i?ICON_BIG:ICON_SMALL,(LPARAM)next); if(icons[i]) DestroyIcon(icons[i]); icons[i]=next;
    }
}
#endif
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
#ifdef VC_MENU
/* Windows offers no public call for a dark menu bar. These are the messages
   its own theme code uses. Without them the bar keeps the system colors. */
typedef struct { HMENU menu; HDC dc; DWORD flags; } BarPaint;
typedef struct { DRAWITEMSTRUCT item; BarPaint bar; int position; } BarItem;
static int paint_bar(HWND w,UINT msg,LPARAM lp) {
    if(!darkMode) return 0;
    if(msg==0x0091) {
        MENUBARINFO info={sizeof info}; RECT r,frame;
        if(!GetMenuBarInfo(w,OBJID_MENU,0,&info) || !GetWindowRect(w,&frame)) return 0;
        r=info.rcBar; OffsetRect(&r,-frame.left,-frame.top);
        FillRect(((BarPaint *)lp)->dc,&r,surface); return 1;
    }
    BarItem *b=(BarItem *)lp; wchar_t text[140]=L"";
    GetMenuStringW(b->bar.menu,b->position,text,140,MF_BYPOSITION);
    HDC dc=b->bar.dc; UINT state=b->item.itemState;
    if(state&(ODS_HOTLIGHT|ODS_SELECTED)) { SetDCBrushColor(dc,face); FillRect(dc,&b->item.rcItem,GetStockObject(DC_BRUSH)); }
    else FillRect(dc,&b->item.rcItem,surface);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,fg);
    DrawTextW(dc,text,-1,&b->item.rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE|(state&ODS_NOACCEL?DT_HIDEPREFIX:0));
    return 1;
}
/* The frame leaves one light line below the bar. */
static void paint_bar_edge(HWND w) {
    MENUBARINFO info={sizeof info}; RECT frame;
    if(!darkMode || !GetMenuBarInfo(w,OBJID_MENU,0,&info) || !GetWindowRect(w,&frame)) return;
    RECT r=info.rcBar; OffsetRect(&r,-frame.left,-frame.top);
    r.top=r.bottom; r.bottom++;
    HDC dc=GetWindowDC(w); FillRect(dc,&r,surface); ReleaseDC(w,dc);
}
#endif
#if defined(VC_MENU) || defined(IDE)
/* Drop-down menus follow one setting for the whole process. */
static void theme_popups(void) {
    HMODULE ux=GetModuleHandleW(L"uxtheme.dll");
    int (WINAPI *mode)(int)=ux?(int (WINAPI *)(int))(void *)GetProcAddress(ux,MAKEINTRESOURCEA(135)):NULL;
    void (WINAPI *flush)(void)=ux?(void (WINAPI *)(void))(void *)GetProcAddress(ux,MAKEINTRESOURCEA(136)):NULL;
    if(mode) mode(darkMode?2:3);
    if(flush) flush();
}
#endif
#ifdef VC_MICE
/* The mouse comes, goes and presses its right button. */
static LRESULT CALLBACK mouse_events(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    const Item *i=(const Item *)data;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(c,mouse_events,id);
    else if(msg==WM_MOUSEMOVE && !GetPropW(c,L"VCInside")) {
        TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,c,0}; TrackMouseEvent(&t);
        SetPropW(c,L"VCInside",(HANDLE)1); if(i->enter) i->enter(&form);
    } else if(msg==WM_MOUSELEAVE && RemovePropW(c,L"VCInside") && i->depart) i->depart(&form);
    else if(msg==WM_CONTEXTMENU && i->right) { i->right(&form); return 0; }
    return DefSubclassProc(c,msg,wp,lp);
}
#endif
/* Apply the properties that need messages rather than window styles. */
static void set_up(HWND c,const Item *i) {
    if(i->color) SetPropW(c,L"VCColor",(HANDLE)(INT_PTR)i->color);
    if(i->back) SetPropW(c,L"VCBack",(HANDLE)(INT_PTR)i->back);
    if(i->tag) SetPropW(c,L"VCTag",(HANDLE)i->tag);
    if((i->kind==DriveListBox || i->kind==DirListBox || i->kind==FileListBox) && !(i->style&P_PLAIN)) SetPropW(c,L"VCIcons",(HANDLE)1);
    if(i->kind==Button && (i->picture || i->image)) vc_picture(c,i->picture?i->picture:L"",i->image);
#ifdef VC_MICE
    if(i->enter || i->depart || i->right) SetWindowSubclass(c,mouse_events,77,(DWORD_PTR)i);
#endif
    if(i->kind==ComboBox || i->kind==DriveListBox) {
        if(i->cue) { SendMessageW(c,CB_SETCUEBANNER,0,(LPARAM)i->cue); SetPropW(c,L"VCCue",(HANDLE)i->cue); }
        if(i->limit) SendMessageW(c,CB_LIMITTEXT,i->limit,0);
        if(i->rows) SendMessageW(c,CB_SETMINVISIBLE,i->rows,0);
        if(i->cue && !i->pick && i->kind==ComboBox) SendMessageW(c,CB_SETCURSEL,(WPARAM)-1,0);
    } else if(i->kind==TextBox || i->kind==Edit) {
        if(i->cue) SendMessageW(c,EM_SETCUEBANNER,TRUE,(LPARAM)i->cue);
        if(i->limit) SendMessageW(c,EM_SETLIMITTEXT,i->limit,0);
    } else if((i->kind==CheckBox || i->kind==Radio) && (i->style&P_CHECKED)) SendMessageW(c,BM_SETCHECK,BST_CHECKED,0);
}
static void show_choice(HWND c) {
    wchar_t s[1024]; int i=(int)SendMessageW(c,CB_GETCURSEL,0,0);
    if(i>=0 && SendMessageW(c,CB_GETLBTEXTLEN,(WPARAM)i,0)<1024) { SendMessageW(c,CB_GETLBTEXT,(WPARAM)i,(LPARAM)s); SetWindowTextW(c,s); }
}
#ifndef IDE
/* Enter presses the button with the focus, or else the Default button.
   Esc presses the Cancel button. */
static void press(int enter) {
    const Item *found=NULL; HWND focus=GetFocus();
    for(size_t j=0;j<_countof(items);j++) if(items[j].kind==Button) {
        HWND c=control(&items[j]);
        if(!IsWindowEnabled(c) || !(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)) continue;
        if(enter && c==focus) { found=&items[j]; break; }
        if(!found && (items[j].style&(enter?P_DEFAULT:P_CANCEL))) found=&items[j];
    }
    if(found && found->click) found->click(&form);
}
static void add_tips(HWND w) {
    HWND tips=NULL;
    for(size_t j=0;j<_countof(items);j++) if(items[j].tip) {
        if(!tips) {
            tips=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,NULL,WS_POPUP|TTS_NOPREFIX|TTS_ALWAYSTIP,0,0,0,0,w,NULL,GetModuleHandleW(NULL),NULL);
            if(!tips) return;
            SendMessageW(tips,TTM_SETMAXTIPWIDTH,0,px(360));
            if(darkMode) SetWindowTheme(tips,L"DarkMode_Explorer",NULL);
        }
        TTTOOLINFOW tool={sizeof tool,TTF_IDISHWND|TTF_SUBCLASS,w};
        tool.uId=(UINT_PTR)control(&items[j]); tool.lpszText=(wchar_t *)items[j].tip;
        SendMessageW(tips,TTM_ADDTOOLW,0,(LPARAM)&tool);
    }
}
#endif
#ifdef VC_PAGES
/* A control on a page is a neighbor of the tab control, not its child. The
   page decides whether it can be seen, and ui_visible whether it may be. */
static const Item *holder(const Item *i) {
    for(size_t j=0;i->holder && j<_countof(items);j++) if(items[j].kind==TabControl && !wcscmp(items[j].name,i->holder)) return items+j;
    return NULL;
}
static int page_depth(const Item *i) { int n=0; while(n<8 && (i=holder(i))!=NULL) n++; return n; }
static int on_page(const Item *i) {
    const Item *tabs; int n=0;
    for(;n<8 && (tabs=holder(i))!=NULL;n++,i=tabs) {
        HWND c=control(tabs); int count=(int)SendMessageW(c,LB_GETCOUNT,0,0);
        if(GetPropW(c,L"VCHidden") || (int)SendMessageW(c,LB_GETCURSEL,0,0)!=max(0,min(i->page,count)-1)) return 0;
    }
    return 1;
}
static void arrange_pages(void) {
    for(int show=0;show<2;show++) for(size_t j=0;j<_countof(items);j++) if(items[j].holder && items[j].kind!=Timer) {
        HWND c=control(&items[j]); int seen=!GetPropW(c,L"VCHidden") && on_page(items+j);
        if(seen!=show || seen==!!(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)) continue;
        if(!seen && (GetFocus()==c || IsChild(c,GetFocus())) && holder(items+j)) SetFocus(control(holder(items+j)));
        ShowWindow(c,show?SW_SHOWNA:SW_HIDE);
    }
}
#else
static int page_depth(const Item *i) { (void)i; return 0; }
#endif
/* Shared native window procedure for generated applications and the IDE.
   IDE-only branches delegate workspace commands to Main.c. Ordinary forms
   dispatch control notifications through their generated binding tables. */
static LRESULT CALLBACK events(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
#ifdef IDE
    if (form.state.loaded && ide_message(msg,wp,lp)) return 0;
#endif
#if defined(VC_MENU) || defined(VC_ON_KEY)
    static UINT keyMessage;
    if(!keyMessage) keyMessage=RegisterWindowMessageW(L"VisualC.Key");
    if(msg==keyMessage) {
        int key=(int)wp;
#ifdef VC_MENU
        int mods=(GetKeyState(VK_CONTROL)<0?1:0)|(GetKeyState(VK_SHIFT)<0?2:0)|(GetKeyState(VK_MENU)<0?4:0);
        for(size_t j=0;j<_countof(menuItems);j++) if(menuItems[j].key==key && menuItems[j].mods==mods) {
            if(menuItems[j].click) menuItems[j].click(&form);
            return 1;
        }
#endif
#ifdef VC_ON_KEY
        vc_key=key; vc_cancelled=0;
        VC_ON_KEY(&form);
        return vc_cancelled;
#else
        return 0;
#endif
    }
#endif
    switch (msg) {
#ifdef VC_MENU
    case 0x0091: case 0x0092:
        if(paint_bar(w,msg,lp)) return 0;
        break;
    case WM_NCPAINT: case WM_NCACTIVATE: {
        LRESULT result=DefWindowProcW(w,msg,wp,lp);
        paint_bar_edge(w); return result;
    }
#endif
    case WM_CREATE:
#ifdef VC_WIDGETS
        vc_widget_class();
#endif
        for (size_t j=0;j<_countof(items);j++) {
            const Item *i=&items[j];
            if (!i->kind) continue;
            DWORD style=i->style&P_SKIP?0:WS_TABSTOP;
            PCWSTR cls=L"BUTTON";
            switch (i->kind) {
            case Label: cls=L"STATIC"; style=(i->align==1?SS_LEFT:i->align==3?SS_RIGHT:SS_CENTER)|(i->style&P_WRAP?SS_EDITCONTROL:SS_CENTERIMAGE)|(i->style&P_DOTS?SS_ENDELLIPSIS:0)|SS_NOPREFIX|SS_NOTIFY; break;
            case Button: style|=BS_OWNERDRAW; break;
            case Radio: style|=BS_AUTORADIOBUTTON; if(!j || items[j-1].kind!=Radio || items[j-1].page!=i->page) style|=WS_GROUP; break;
            case CheckBox: style|=BS_AUTOCHECKBOX; break;
            case ListBox: cls=L"LISTBOX"; style|=LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|(i->style&P_SORTED?LBS_SORT:0)|(i->style&P_MANY?LBS_EXTENDEDSEL:0); break;
            case ComboBox: cls=L"COMBOBOX"; style|=(i->style&P_EDITABLE?CBS_DROPDOWN|CBS_AUTOHSCROLL:CBS_DROPDOWNLIST)|WS_VSCROLL|(i->style&P_SORTED?CBS_SORT:0); break;
            case TextBox: cls=L"EDIT"; style|=ES_AUTOHSCROLL|(i->align==2?ES_CENTER:i->align==3?ES_RIGHT:0)|
                (i->style&P_PASSWORD?ES_PASSWORD:0)|(i->style&P_DIGITS?ES_NUMBER:0)|(i->letters==1?ES_UPPERCASE:i->letters==2?ES_LOWERCASE:0); break;
            case Edit:
#ifdef IDE
                LoadLibraryW(L"Msftedit.dll"); cls=L"RICHEDIT50W"; style|=WS_CLIPSIBLINGS;
#else
                cls=L"EDIT";
#endif
                style|=ES_MULTILINE|ES_WANTRETURN|ES_AUTOVSCROLL|(i->bars==2?0:WS_VSCROLL);
                if(!(i->style&P_WRAP)) style|=ES_AUTOHSCROLL|(i->bars?0:WS_HSCROLL);
                break;
            default: control_style(i,&cls,&style); break;
            }
            if(j && items[j-1].kind==Radio && i->kind!=Radio) style|=WS_GROUP;
            if(i->border==2 && i->kind!=TextBox) style|=WS_BORDER;
            if((i->focus || i->leave || i->twice) && !wcscmp(cls,L"BUTTON")) style|=BS_NOTIFY;
            /* An edit box created with a plain border draws it inside its text area. */
            HWND c=CreateWindowExW(i->kind==TextBox && i->border!=1?WS_EX_CLIENTEDGE:0,cls,
                i->text,WS_CHILD|(i->kind==Timer || (i->style&P_HIDDEN)?0:WS_VISIBLE)|style,0,0,1,1,w,(HMENU)(100+j),GetModuleHandleW(NULL),NULL);
            if (!c) return -1;
            if (i->kind==ListBox || i->kind==ComboBox) {
                wchar_t buf[1024],*ctx=NULL;
                wcscpy_s(buf,1024,i->text);
                for (wchar_t *p=wcstok_s(buf,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx))
                    SendMessageW(c,i->kind==ListBox?LB_ADDSTRING:CB_ADDSTRING,0,(LPARAM)p);
                int pick=max(0,i->pick-1);
                if(i->style&P_MANY) { if(i->pick) SendMessageW(c,LB_SETSEL,TRUE,pick); }
                else SendMessageW(c,i->kind==ListBox?LB_SETCURSEL:CB_SETCURSEL,pick,0);
            }
            set_up(c,i);
            if(i->style&P_HIDDEN) SetPropW(c,L"VCHidden",(HANDLE)1);
            *(HWND *)((char *)&form+i->offset)=c;
            if (i->kind>ComboBox) init_extra(w,c,i,j);
            if((i->style&P_READONLY) && (i->kind==TextBox || i->kind==Edit || i->kind==OLE || i->kind==RichTextBox)) SendMessageW(c,EM_SETREADONLY,TRUE,0);
            if(i->style&P_DISABLED) EnableWindow(c,FALSE);
        }
        /* Frames and tab controls lie behind the controls on them. */
        for(int depth=8;depth>=0;depth--) for(int kind=0;kind<2;kind++) for(size_t j=_countof(items);j--;)
            if(items[j].kind==(kind?Frame:TabControl) && page_depth(items+j)==depth) SetWindowPos(control(&items[j]),HWND_BOTTOM,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
        /* Tab follows window order. Numbered controls come first, lowest at
           the top. The others keep their design order behind them. */
        for(int last=INT_MAX;;) {
            int highest=0;
            for(size_t j=0;j<_countof(items);j++) if(items[j].tab<last && items[j].tab>highest) highest=items[j].tab;
            if(!highest) break;
            for(size_t j=_countof(items);j--;) if(items[j].kind && items[j].kind!=TabControl && items[j].tab==highest)
                SetWindowPos(control(&items[j]),HWND_TOP,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
            last=highest;
        }
        palette(w); layout(w,GetDpiForWindow(w));
#ifdef VC_PAGES
        arrange_pages();
#endif
#ifndef IDE
        add_tips(w);
#endif
#ifdef VC_DB
        bind_controls();
#endif
#ifdef VC_AX
        for (size_t j=0;j<_countof(items);j++)
            if (items[j].kind==ActiveX) vc_ax_open(control(&items[j]),items[j].text);
#endif
#ifdef VC_ON_LOAD
        VC_ON_LOAD(&form);
#endif
#ifdef IDE
        on_load(&form); palette(w);
#endif
        return 0;
#ifdef VC_PAGES
    case VCM_PAGES: {
        unsigned j=lp?(unsigned)GetDlgCtrlID((HWND)lp)-100u:_countof(items);
        int mine=j<_countof(items) && items[j].holder && items[j].kind!=Timer;
        if(lp && !mine && j<_countof(items)) ShowWindow((HWND)lp,GetPropW((HWND)lp,L"VCHidden")?SW_HIDE:SW_SHOWNA);
        arrange_pages(); return lp!=0;
    }
#endif
#ifdef VC_WIDGETS
    case WM_NOTIFY: {
        NMHDR *n=(NMHDR *)lp; LRESULT out=0; int code=vc_widget_notify(n,&out);
        if(code>=0) SendMessageW(w,WM_COMMAND,MAKEWPARAM(n->idFrom,code),(LPARAM)n->hwndFrom);
        return out;
    }
#endif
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
#ifdef VC_MENU
        if(!lp && LOWORD(wp)>=MENU_ID && LOWORD(wp)<MENU_ID+VC_MENU) {
            if(menuItems[LOWORD(wp)-MENU_ID].click) menuItems[LOWORD(wp)-MENU_ID].click(&form);
            return 0;
        }
#endif
#ifndef IDE
        /* IsDialogMessage turns Enter and Esc into these two numbers. */
        if((LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL) && !HIWORD(wp)) { press(LOWORD(wp)==IDOK); return 0; }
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
            int notification=(k==TextBox || k==Edit || k==OLE || k==RichTextBox)?EN_CHANGE:
                (k==ListBox || k==DirListBox || k==FileListBox)?LBN_SELCHANGE:(k==ComboBox || k==DriveListBox)?CBN_SELCHANGE:BN_CLICKED;
            if (k==ComboBox && (items[j].style&P_EDITABLE)) {
                /* The box still shows the old text during this message. */
                if(HIWORD(wp)==CBN_SELCHANGE) show_choice((HWND)lp);
                if(HIWORD(wp)==CBN_EDITCHANGE) { items[j].click(&form); return 0; }
            }
            if (HIWORD(wp)==notification) items[j].click(&form);
        }
        if (j<_countof(items) && lp && (HWND)lp==control(&items[j])) {
            const Item *i=items+j;
            int code=HIWORD(wp),k=i->kind,gain,lose,twice;
            switch(k) {
            case TextBox: case Edit: case OLE: case RichTextBox: gain=EN_SETFOCUS; lose=EN_KILLFOCUS; twice=-1; break;
            case ListBox: case DirListBox: case FileListBox: gain=LBN_SETFOCUS; lose=LBN_KILLFOCUS; twice=LBN_DBLCLK; break;
            case ComboBox: case DriveListBox: gain=CBN_SETFOCUS; lose=CBN_KILLFOCUS; twice=-1; break;
            case Button: case CheckBox: case Radio: case Data: case TabControl: case Slider: case NumberBox: case DatePicker:
            case Calendar: case ListView: case TreeView: case LinkLabel: gain=BN_SETFOCUS; lose=BN_KILLFOCUS; twice=BN_DBLCLK; break;
            default: gain=lose=-1; twice=STN_DBLCLK; break;
            }
            if(code==gain && k==TextBox && (i->style&P_SELECT)) PostMessageW((HWND)lp,EM_SETSEL,0,-1);
            if(code==gain && i->focus) i->focus(&form);
            if(code==lose && i->leave) i->leave(&form);
            if(code==twice && i->twice) i->twice(&form);
        }
        return 0;
    }
    case WM_GETMINMAXINFO: {
#ifndef VC_LEAST_WIDTH
#define VC_LEAST_WIDTH WIDTH_DIP
#endif
#ifndef VC_LEAST_HEIGHT
#define VC_LEAST_HEIGHT HEIGHT_DIP
#endif
        RECT r={0,0,px(VC_LEAST_WIDTH),px(VC_LEAST_HEIGHT)}; MINMAXINFO *limits=(MINMAXINFO *)lp;
        AdjustWindowRectExForDpi(&r,FORM_STYLE,HAS_MENU,0,dpi);
        limits->ptMinTrackSize=(POINT){r.right-r.left,r.bottom-r.top};
        /* What the border and the title add to the inside. */
        int edgeX=r.right-r.left-px(VC_LEAST_WIDTH),edgeY=r.bottom-r.top-px(VC_LEAST_HEIGHT); (void)edgeX; (void)edgeY;
#ifdef VC_MOST_WIDTH
        limits->ptMaxTrackSize.x=max(limits->ptMinTrackSize.x,px(VC_MOST_WIDTH)+edgeX);
#endif
#ifdef VC_MOST_HEIGHT
        limits->ptMaxTrackSize.y=max(limits->ptMinTrackSize.y,px(VC_MOST_HEIGHT)+edgeY);
#endif
        return 0;
    }
#ifdef VC_NOBAR
    /* Without a title bar every empty spot moves the window. */
    case WM_NCHITTEST: { LRESULT at=DefWindowProcW(w,msg,wp,lp); return at==HTCLIENT?HTCAPTION:at; }
#endif
    case WM_SIZE:
        if (wp!=SIZE_MINIMIZED && normal) {
            layout(w,dpi);
#ifdef VC_ON_RESIZE
            VC_ON_RESIZE(&form);
#endif
        }
        return 0;
    case WM_DPICHANGED: {
        RECT *r=(RECT *)lp;
#ifdef IDE
        set_icons(w,HIWORD(wp));
#endif
#ifdef VC_ICON
        form_icon(w,HIWORD(wp));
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
    /* Windows shows new parts of a window in white until they are painted.
       Paint them at once, because the next message may have to wait. */
    case WM_WINDOWPOSCHANGED: {
        const WINDOWPOS *at=(const WINDOWPOS *)lp; int shown=(at->flags&SWP_SHOWWINDOW)!=0,sized=!(at->flags&SWP_NOSIZE);
        LRESULT result=DefWindowProcW(w,msg,wp,lp);
        if (form.state.loaded && surface && (shown || sized) && IsWindowVisible(w) && !IsIconic(w))
            RedrawWindow(w,NULL,NULL,RDW_UPDATENOW|RDW_ALLCHILDREN|(shown?RDW_INVALIDATE:0));
        return result;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(w,&ps);
        if (surface) FillRect(dc,&ps.rcPaint,surface);
        if (form.state.loaded) ide_paint(dc);
        EndPaint(w,&ps); return 0;
    }
#else
    case WM_ERASEBKGND: {
        RECT r; GetClientRect(w,&r); FillRect((HDC)wp,&r,surface); return 1;
    }
#endif
    case WM_SETCURSOR: {
        static const PCWSTR shapes[]={IDC_ARROW,IDC_HAND,IDC_CROSS,IDC_IBEAM,IDC_WAIT,IDC_HELP,IDC_SIZEALL,IDC_NO};
        unsigned j=(unsigned)GetDlgCtrlID((HWND)wp)-100u;
        if(LOWORD(lp)!=HTCLIENT || (HWND)wp==w || j>=_countof(items) || control(items+j)!=(HWND)wp || !items[j].cursor) break;
        SetCursor(LoadCursorW(NULL,shapes[items[j].cursor-1])); return TRUE;
    }
    case WM_CTLCOLORSCROLLBAR:
        SetBkColor((HDC)wp,bg); return (LRESULT)surface;
    case WM_CTLCOLORBTN: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp,ink_of((HWND)lp,fg));
        if(!highContrast && GetPropW((HWND)lp,L"VCBack")) {
            SetBkColor((HDC)wp,back_of((HWND)lp,bg)); SetDCBrushColor((HDC)wp,back_of((HWND)lp,bg));
            return (LRESULT)GetStockObject(DC_BRUSH);
        }
        SetBkColor((HDC)wp,msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX?field:bg);
        return (LRESULT)(msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX?paper:surface);
    case WM_DRAWITEM: if (!draw_extra((DRAWITEMSTRUCT *)lp)) draw_button((DRAWITEMSTRUCT *)lp); return TRUE;
#ifdef IDE
    case WM_CLOSE: if (!can_close(&form)) return 0; workspace_settings(1); leave_workspace(); break;
#endif
#if defined(VC_FORM) && (VC_FORM!=VC_START || defined(VC_ON_CLOSE))
    case WM_CLOSE:
#ifdef VC_ON_CLOSE
        vc_cancelled=0; VC_ON_CLOSE(&form);
        if(vc_cancelled) return 0;
#endif
#if VC_FORM!=VC_START
        ShowWindow(w,SW_HIDE); return 0;
#else
        break;
#endif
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
    /* Explorer passes a project. Resolve it before the folder changes. */
    wchar_t project[MAX_PATH]=L"";
    if(*args && wcsncmp(args,L"--",2)) {
        wchar_t *from=args+(*args=='"'),*end=wcschr(from,'"'); if(*args=='"' && end) *end=0;
        if(!GetFullPathNameW(from,MAX_PATH,project,NULL)) *project=0;
    }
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
#ifdef IDE
    cls.style=CS_DBLCLKS;
#endif
    cls.hCursor=LoadCursorW(NULL,IDC_ARROW); cls.lpszClassName=VC_CLASS;
    if (!RegisterClassW(&cls)) return 0;
    RECT r={0,0,px(WIDTH_DIP),px(HEIGHT_DIP)};
    AdjustWindowRectExForDpi(&r,FORM_STYLE,HAS_MENU,0,dpi);
    HMENU bar=NULL;
#ifdef VC_MENU
    HMENU drop=NULL; bar=CreateMenu();
    for(size_t j=0;j<_countof(menuItems);j++) {
        if(!menuItems[j].level) { drop=CreatePopupMenu(); AppendMenuW(bar,MF_POPUP,(UINT_PTR)drop,menuItems[j].text); }
        else if(menuItems[j].text) AppendMenuW(drop,menuItems[j].click?MF_STRING:MF_STRING|MF_GRAYED,MENU_ID+j,menuItems[j].text);
        else AppendMenuW(drop,MF_SEPARATOR,0,NULL);
    }
#endif
    HWND owner=NULL;
#ifdef VC_NOTASK
    /* A window with an owner has no button in the taskbar. */
    owner=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"",WS_POPUP,0,0,0,0,NULL,NULL,instance,NULL);
#endif
    HWND w=CreateWindowW(cls.lpszClassName,TITLE,(FORM_STYLE)|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,owner,bar,instance,NULL);
    if (!w) return 0;
#ifdef VC_ICON
    form_icon(w,GetDpiForWindow(w));
#endif
#ifdef VC_NOCLOSE
    EnableMenuItem(GetSystemMenu(w,FALSE),SC_CLOSE,MF_BYCOMMAND|MF_GRAYED);
#endif
#ifdef VC_NOBAR
    { int corners=2; DwmSetWindowAttribute(w,33,&corners,sizeof corners); } /* Round on Windows 11. */
#endif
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
#ifdef VC_TOPMOST
    SetWindowPos(w,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE);
#endif
#ifdef VC_OPACITY
    SetWindowLongPtrW(w,GWL_EXSTYLE,GetWindowLongPtrW(w,GWL_EXSTYLE)|WS_EX_LAYERED);
    SetLayeredWindowAttributes(w,0,VC_OPACITY*255/100,LWA_ALPHA);
#endif
#ifdef VC_MAXIMIZED
    ShowWindow(w,SW_SHOWMAXIMIZED); return 1;
#else
    ShowWindow(w,SW_SHOWNORMAL); return 1;
#endif
}
#if VC_FORM==VC_START
int WINAPI wWinMain(_In_ HINSTANCE instance,_In_opt_ HINSTANCE prev,_In_ PWSTR args,_In_ int show) {
    (void)instance; (void)prev; (void)args; (void)show;
    OleInitialize(NULL);
    if (!ui_show(VC_START)) return 2;
    MSG msg; int result;
    while ((result=GetMessageW(&msg,NULL,0,0))>0) {
        if (vc_idle) vc_idle();
        HWND root=GetAncestor(msg.hwnd,GA_ROOT);
        if (root && vc_key_event(root,&msg)) continue;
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
    /* A test can be busy for longer than Windows waits for an answer. */
    if (!wcsncmp(args,L"--",2)) DisableProcessWindowsGhosting();
    if (!wcscmp(args,L"--self-test")) return self_test();
    if (!wcscmp(args,L"--visual-test")) return visual_test();
    if (!wcscmp(args,L"--feature-test")) return feature_test();
    if (!wcscmp(args,L"--project-test")) return project_test();
    if (!wcscmp(args,L"--paint-test")) return paint_test();
    if (!wcscmp(args,L"--workspace-test")) return workspace_test();
    if (!wcscmp(args,L"--code-test")) return code_test();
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
    else if(*project) open_named(project);
    /* Windows shows an empty window first. Keep it out of sight until every
       part of it has been drawn. */
    BOOL cloak=TRUE; DwmSetWindowAttribute(w,DWMWA_CLOAK,&cloak,sizeof cloak);
    ShowWindow(w,show==SW_SHOWNORMAL?SW_SHOWMAXIMIZED:show);
    RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
    cloak=FALSE; DwmSetWindowAttribute(w,DWMWA_CLOAK,&cloak,sizeof cloak);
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


