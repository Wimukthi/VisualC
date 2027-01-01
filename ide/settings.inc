#include <shellapi.h>
static INT_PTR dialog_colors(UINT msg,WPARAM wp) {
    if(msg!=WM_CTLCOLORDLG && msg!=WM_CTLCOLORSTATIC && msg!=WM_CTLCOLOREDIT && msg!=WM_CTLCOLORLISTBOX && msg!=WM_CTLCOLORBTN) return FALSE;
    COLORREF color=(msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX)?back:panel;
    HDC dc=(HDC)wp;
    SetTextColor(dc,ink); SetBkColor(dc,color); SetDCBrushColor(dc,color);
    return (INT_PTR)GetStockObject(DC_BRUSH);
}
int vc_box(HWND,PCWSTR,PCWSTR,UINT,PCWSTR,wchar_t **);
/* Every question and notice of the IDE. The type of answer picks the icon. */
static int vc_message(HWND parent,PCWSTR text,PCWSTR titleText,UINT flags) {
    if(!(flags&MB_ICONMASK)) flags|=(flags&MB_TYPEMASK)==MB_OK?MB_ICONINFORMATION:MB_ICONQUESTION;
    return vc_box(parent,text,titleText,flags,NULL,NULL);
}
#include "dress.inc"
static void themes(HWND w,int id,int currentTheme) {
    PCWSTR entries[]={L"Follow Windows",L"Light",L"Dark"};
    SendDlgItemMessageW(w,id,CB_RESETCONTENT,0,0);
    for(int i=0;i<3;i++) SendDlgItemMessageW(w,id,CB_ADDSTRING,0,(LPARAM)entries[i]);
    SendDlgItemMessageW(w,id,CB_SETCURSEL,currentTheme,0);
}
#include "options.inc"
#include "browser.inc"
#include "search.inc"
void startup_preferences(void) {
    preferences(0); apply_options(); SetTimer(frame,63,60000,NULL);
    if(options.updates) SetTimer(frame,60,4000,NULL);
    /* Normal launches only. Tests leave other folders alone. */
    HANDLE sweep=CreateThread(NULL,0,sweep_builds,NULL,0,NULL);
    if(sweep) CloseHandle(sweep);
    SetTimer(frame,49,60000,NULL); SetTimer(frame,50,400,NULL);
}
/* Each piece of the About page is a real designer control. Paint in
   its local coordinates, so Windows handles positioning and DPI changes.
   Keep version and build time dynamic even in translated captions. */
static void about_token(HWND w,int id,PCWSTR token,PCWSTR value) {
    wchar_t text[256],result[320];
    GetDlgItemTextW(w,id,text,256);
    wchar_t *at=wcsstr(text,token);
    if(!at) return;
    *at=0;
    swprintf_s(result,320,L"%s%s%s",text,value,at+wcslen(token));
    SetDlgItemTextW(w,id,result);
}
static void about_art(HWND w,DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    int saved=SaveDC(dc),id=(int)item->CtlID;
    RECT r=item->rcItem;
    int detail=id>=430 && id<438;
    SetDCBrushColor(dc,detail?back:panel);
    FillRect(dc,&r,GetStockObject(DC_BRUSH));
    SetBkMode(dc,TRANSPARENT);
    HFONT titleFont=NULL;
    if(id==402) {
        int n=min(r.right,r.bottom);
        HICON mark=LoadImageW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(101),IMAGE_ICON,n,n,0);
        if(mark) {
            DrawIconEx(dc,(r.right-n)/2,(r.bottom-n)/2,mark,n,n,0,NULL,DI_NORMAL);
            DestroyIcon(mark);
        }
    } else {
        wchar_t text[320];
        GetWindowTextW(item->hwndItem,text,320);
        if(id==401) titleFont=CreateFontW(-r.bottom*7/10,0,0,0,FW_BOLD,0,0,0,
            DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        SelectObject(dc,titleFont?titleFont:(HFONT)SendMessageW(w,WM_GETFONT,0,0));
        COLORREF green=GetRValue(panel)<128?RGB(63,218,178):RGB(0,123,96);
        SetTextColor(dc,id==407?green:id==403 || (detail && !(id&1))?muted:ink);
        if(detail) r.left+=dip(10);
        DrawTextW(dc,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    }
    RestoreDC(dc,saved);
    if(titleFont) DeleteObject(titleFont);
}
static INT_PTR CALLBACK about_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(104,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) {
        about_token(w,407,L"{version}",VC_VERSION_W);
        about_token(w,433,L"{build}",VC_WIDEN(__DATE__) L"   ·   " VC_WIDEN(__TIME__));
        CheckDlgButton(w,404,options.updates?BST_CHECKED:BST_UNCHECKED);
        SetPropW(GetDlgItem(w,406),L"VisualC.Primary",(HANDLE)1);
        theme_window(w); return TRUE;
    }
    if(msg==WM_DRAWITEM && (wp==401 || wp==402 || wp==403 || wp==407 || (wp>=430 && wp<438))) { about_art(w,(DRAWITEMSTRUCT *)lp); return TRUE; }
    if(msg==WM_COMMAND) switch(LOWORD(wp)) {
    case 404: options.updates=IsDlgButtonChecked(w,404)==BST_CHECKED; preferences(1); return TRUE;
    case 405: ShellExecuteW(w,L"open",L"https://github.com/Wimukthi/VisualC",NULL,NULL,SW_SHOWNORMAL); return TRUE;
    case 406: EndDialog(w,IDOK); check_updates(1); return TRUE;
    case IDOK: case IDCANCEL: EndDialog(w,IDOK); return TRUE;
    }
    return dialog_colors(msg,wp);
}
static INT_PTR CALLBACK settings_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(102,wp,lp)) return TRUE;
    if (msg==WM_INITDIALOG) {
        dress(w,L"Project Properties",L"Name, version and compiler choices for the finished program.");
        themes(w,206,settings.theme);
        SendDlgItemMessageW(w,207,CB_ADDSTRING,0,(LPARAM)L"High   /W4");
        SendDlgItemMessageW(w,207,CB_ADDSTRING,0,(LPARAM)L"Standard   /W3");
        SendDlgItemMessageW(w,207,CB_SETCURSEL,settings.warn,0);
        CheckDlgButton(w,208,settings.symbols);
        wchar_t ver[40]; swprintf_s(ver,40,L"%d.%d.%d",settings.major,settings.minor,settings.patch);
        SetDlgItemTextW(w,205,ver); SendDlgItemMessageW(w,205,EM_SETLIMITTEXT,17,0);
        SendDlgItemMessageW(w,201,EM_SETLIMITTEXT,48,0);
        SetDlgItemTextW(w,201,settings.name);
        for(int i=0;i<forms;i++) {
            wchar_t name[100];
            swprintf_s(name,100,L"Form%d   %s",i+1,i==active?doc.title:pages[i].layout.title);
            SendDlgItemMessageW(w,202,CB_ADDSTRING,0,(LPARAM)name);
        }
        PCWSTR opts[]={L"Speed   /O2",L"Small executable   /O1",L"Disabled   /Od"};
        for(int i=0;i<3;i++) SendDlgItemMessageW(w,203,CB_ADDSTRING,0,(LPARAM)opts[i]);
        SendDlgItemMessageW(w,204,CB_ADDSTRING,0,(LPARAM)L"Allow warnings");
        SendDlgItemMessageW(w,204,CB_ADDSTRING,0,(LPARAM)L"Treat as errors   /WX");
        SendDlgItemMessageW(w,202,CB_SETCURSEL,first-1,0);
        SendDlgItemMessageW(w,203,CB_SETCURSEL,settings.optimize,0);
        SendDlgItemMessageW(w,204,CB_SETCURSEL,settings.strict,0);
        return TRUE;
    }
    if (msg==WM_COMMAND && LOWORD(wp)==IDOK) {
        Settings next={0};
        GetDlgItemTextW(w,201,next.name,49);
        if (!valid_export(next.name)) {
            vc_message(w,L"Choose a non-reserved filename using letters A-Z, digits, underscores or hyphens.",L"Export name",MB_ICONWARNING);
            return TRUE;
        }
        wchar_t version[24],extra;
        GetDlgItemTextW(w,205,version,24);
        if(version[wcsspn(version,L"0123456789.")] || swscanf(version,L"%5d.%5d.%5d%lc",&next.major,&next.minor,&next.patch,&extra)!=3 ||
           next.major>65535 || next.minor>65535 || next.patch>65535) {
            vc_message(w,L"Enter three numbers from 0 to 65535, for example 1.0.0.",L"Application version",MB_OK); return TRUE;
        }
        next.theme=(int)SendDlgItemMessageW(w,206,CB_GETCURSEL,0,0);
        next.warn=(int)SendDlgItemMessageW(w,207,CB_GETCURSEL,0,0);
        next.symbols=IsDlgButtonChecked(w,208)==BST_CHECKED;
        int start=1+(int)SendDlgItemMessageW(w,202,CB_GETCURSEL,0,0);
        next.optimize=(int)SendDlgItemMessageW(w,203,CB_GETCURSEL,0,0);
        next.strict=(int)SendDlgItemMessageW(w,204,CB_GETCURSEL,0,0);
        if (start && next.optimize>=0 && next.strict>=0 && (start!=first || memcmp(&next,&settings,sizeof next))) {
            settings=next; first=start; cached=0; dirty=1; title();
            note(L"Project settings changed   •   Ctrl+S to save   •   Debugger builds use /Od");
        }
        EndDialog(w,IDOK); return TRUE;
    }
    if (msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
    (void)lp; return dialog_colors(msg,wp);
}
