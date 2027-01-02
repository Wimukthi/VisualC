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
/* The head of the page has a tint and a large pair of braces. Labels paint
   their own piece of it, so x and y say where that piece begins. */
static void about_back(HWND w,HDC dc,int x,int y) {
    RECT all,key,foot; GetClientRect(w,&all);
    GetWindowRect(GetDlgItem(w,430),&key); GetWindowRect(GetDlgItem(w,IDOK),&foot); MapWindowPoints(NULL,w,(POINT *)&key,2); MapWindowPoints(NULL,w,(POINT *)&foot,2);
    int head=key.top-dip(14),line_=foot.top-dip(12),dark=GetRValue(panel)<128; COLORREF tint=RGB(26,104,213);
    RECT body={0,head,all.right,all.bottom}; OffsetRect(&body,-x,-y);
    SetDCBrushColor(dc,panel); FillRect(dc,&body,GetStockObject(DC_BRUSH));
    for(int i=0;i<all.right;i++) {
        RECT column={i-x,-y,i+1-x,head-y}; if(!RectVisible(dc,&column)) continue;
        /* In thousandths, because whole percents show as stripes. */
        int part=(dark?340:200)-(dark?280:160)*i/all.right;
#define MIXED(get) ((get(tint)*part+get(panel)*(1000-part)+500)/1000)
        SetDCBrushColor(dc,RGB(MIXED(GetRValue),MIXED(GetGValue),MIXED(GetBValue)));
#undef MIXED
        FillRect(dc,&column,GetStockObject(DC_BRUSH));
    }
    HFONT large=CreateFontW(-head*3/4,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Consolas");
    HGDIOBJ old=SelectObject(dc,large); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,blend(tint,panel,dark?22:13));
    RECT braces={all.right-head*7/4-x,-y,all.right-dip(12)-x,head-y}; DrawTextW(dc,L"{}",-1,&braces,DT_SINGLELINE|DT_VCENTER|DT_RIGHT|DT_NOPREFIX);
    SelectObject(dc,old); DeleteObject(large);
    RECT edge={-x,head-y,all.right-x,head+1-y},under={-x,line_-y,all.right-x,line_+1-y};
    SetDCBrushColor(dc,line); FillRect(dc,&edge,GetStockObject(DC_BRUSH)); FillRect(dc,&under,GetStockObject(DC_BRUSH));
}
static void about_art(HWND w,DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    int saved=SaveDC(dc),id=(int)item->CtlID,detail=id>=430 && id<438;
    RECT r=item->rcItem; POINT at={0}; MapWindowPoints(item->hwndItem,w,&at,1);
    IntersectClipRect(dc,r.left,r.top,r.right,r.bottom); about_back(w,dc,at.x,at.y); SetBkMode(dc,TRANSPARENT);
    HFONT font=NULL; COLORREF green=GetRValue(panel)<128?RGB(63,218,178):RGB(0,123,96);
    if(id==402) {
        int n=min(r.right,r.bottom);
        HICON mark=LoadImageW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(101),IMAGE_ICON,n,n,0);
        if(mark) {
            DrawIconEx(dc,(r.right-n)/2,(r.bottom-n)/2,mark,n,n,0,NULL,DI_NORMAL);
            DestroyIcon(mark);
        }
    } else {
        wchar_t text[320]; UINT place=DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS;
        GetWindowTextW(item->hwndItem,text,320);
        if(id==401) font=CreateFontW(-r.bottom*3/4,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        else if(id==438) font=CreateFontW(-dip(14),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Consolas");
        else if(detail && !(id&1)) font=CreateFontW(-dip(12),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        SelectObject(dc,font?font:(HFONT)SendMessageW(w,WM_GETFONT,0,0));
        if(id==407) {
            SIZE size; GetTextExtentPoint32W(dc,text,(int)wcslen(text),&size); r.right=min(r.right,size.cx+dip(24));
            smooth_round(dc,0,0,r.right,r.bottom,r.bottom,blend(green,panel,16),blend(green,panel,45),1); place|=DT_CENTER;
        } else if(id==438) {
            smooth_round(dc,0,0,r.right,r.bottom,dip(12),back,line,1); place|=DT_CENTER;
        }
        SetTextColor(dc,id==407 || id==438?green:id==403 || (detail && !(id&1))?muted:ink);
        DrawTextW(dc,text,-1,&r,place);
    }
    RestoreDC(dc,saved);
    if(font) DeleteObject(font);
}
static INT_PTR CALLBACK about_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(104,wp,lp)) return TRUE;
    if(msg==WM_ERASEBKGND) { about_back(w,(HDC)wp,0,0); SetWindowLongPtrW(w,DWLP_MSGRESULT,1); return TRUE; }
    if(msg==WM_INITDIALOG) {
        about_token(w,407,L"{version}",VC_VERSION_W);
        about_token(w,433,L"{build}",VC_WIDEN(__DATE__) L"   ·   " VC_WIDEN(__TIME__));
        CheckDlgButton(w,404,options.updates?BST_CHECKED:BST_UNCHECKED);
        SetPropW(GetDlgItem(w,406),L"VisualC.Primary",(HANDLE)1);
        theme_window(w); return TRUE;
    }
    if(msg==WM_DRAWITEM && (wp==401 || wp==402 || wp==403 || wp==407 || (wp>=430 && wp<439))) { about_art(w,(DRAWITEMSTRUCT *)lp); return TRUE; }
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
        SetDlgItemTextW(w,210,projectKinds[settings.kind].ext);
        if(settings.kind) { EnableWindow(GetDlgItem(w,202),FALSE); EnableWindow(GetDlgItem(w,206),FALSE); SetDlgItemTextW(w,211,L"Only for forms"); }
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
        next.kind=settings.kind;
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
