#include <shellapi.h>
static INT_PTR dialog_colors(UINT msg,WPARAM wp) {
    if(msg!=WM_CTLCOLORDLG && msg!=WM_CTLCOLORSTATIC && msg!=WM_CTLCOLOREDIT && msg!=WM_CTLCOLORLISTBOX && msg!=WM_CTLCOLORBTN) return FALSE;
    COLORREF color=(msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX)?back:panel;
    HDC dc=(HDC)wp;
    SetTextColor(dc,ink); SetBkColor(dc,color); SetDCBrushColor(dc,color);
    return (INT_PTR)GetStockObject(DC_BRUSH);
}
typedef struct { PCWSTR text,title; UINT flags; } Prompt;
static INT_PTR CALLBACK message_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_INITDIALOG) {
        Prompt *p=(Prompt *)lp;
        SetWindowTextW(w,p->title); SetDlgItemTextW(w,501,p->text);
        int type=p->flags&MB_TYPEMASK;
        if(type==MB_OK) {
            ShowWindow(GetDlgItem(w,IDYES),SW_HIDE); ShowWindow(GetDlgItem(w,IDNO),SW_HIDE);
            SetDlgItemTextW(w,IDCANCEL,L"OK");
        } else if(type==MB_YESNO) ShowWindow(GetDlgItem(w,IDCANCEL),SW_HIDE);
        theme_window(w);
        int def=type==MB_OK?IDCANCEL:(p->flags&MB_DEFBUTTON2)?IDNO:IDYES;
        SendMessageW(w,DM_SETDEFID,def,0); SetFocus(GetDlgItem(w,def)); return FALSE;
    }
    if(msg==WM_COMMAND && (LOWORD(wp)==IDYES || LOWORD(wp)==IDNO || LOWORD(wp)==IDCANCEL)) {
        EndDialog(w,LOWORD(wp)); return TRUE;
    }
    return dialog_colors(msg,wp);
}
static int vc_message(HWND parent,PCWSTR text,PCWSTR titleText,UINT flags) {
    Prompt p={text,titleText,flags};
    INT_PTR result=DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(105),parent,message_dialog,(LPARAM)&p);
    return result<0?IDCANCEL:(flags&MB_TYPEMASK)==MB_OK?IDOK:(int)result;
}
static void themes(HWND w,int id,int currentTheme) {
    PCWSTR entries[]={L"Follow Windows",L"Light",L"Dark"};
    SendDlgItemMessageW(w,id,CB_RESETCONTENT,0,0);
    for(int i=0;i<3;i++) SendDlgItemMessageW(w,id,CB_ADDSTRING,0,(LPARAM)entries[i]);
    SendDlgItemMessageW(w,id,CB_SETCURSEL,currentTheme,0);
}
static void option_fields(HWND w,Options o) {
    themes(w,301,o.theme);
    int minValue[]={10,1,2},maxValue[]={32,8,32},values[]={(int)o.editorSize,(int)o.spaces,(int)o.gridSize};
    for(int i=0;i<3;i++) {
        SendDlgItemMessageW(w,302+i,CB_RESETCONTENT,0,0);
        for(int j=minValue[i];j<=maxValue[i];j++) {
            wchar_t value[32]; swprintf_s(value,32,L"%d %s",j,i==1?L"spaces":L"DIP");
            SendDlgItemMessageW(w,302+i,CB_ADDSTRING,0,(LPARAM)value);
        }
        SendDlgItemMessageW(w,302+i,CB_SETCURSEL,values[i]-minValue[i],0);
    }
    DWORD states[]={o.syntax,o.completion,o.diagnostics,o.autoOutput,o.confirmRemove,o.remember,o.updates};
    for(int i=0;i<7;i++) CheckDlgButton(w,305+i,states[i]?BST_CHECKED:BST_UNCHECKED);
}
static INT_PTR CALLBACK options_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    (void)lp;
    if(msg==WM_INITDIALOG) { option_fields(w,options); theme_window(w); return TRUE; }
    if(msg==WM_COMMAND) switch(LOWORD(wp)) {
    case 312: option_fields(w,(Options){0,1,1,1,4,1,1,8,16,0,1}); return TRUE;
    case IDOK: {
        options.theme=(DWORD)SendDlgItemMessageW(w,301,CB_GETCURSEL,0,0);
        options.editorSize=10+(DWORD)SendDlgItemMessageW(w,302,CB_GETCURSEL,0,0);
        options.spaces=1+(DWORD)SendDlgItemMessageW(w,303,CB_GETCURSEL,0,0);
        options.gridSize=2+(DWORD)SendDlgItemMessageW(w,304,CB_GETCURSEL,0,0);
        DWORD *states[]={&options.syntax,&options.completion,&options.diagnostics,&options.autoOutput,&options.confirmRemove,&options.remember,&options.updates};
        for(int i=0;i<7;i++) *states[i]=IsDlgButtonChecked(w,305+i)==BST_CHECKED;
        if(grid>1) grid=(int)options.gridSize;
        preferences(1); EndDialog(w,IDOK);
        KillTimer(frame,45); KillTimer(frame,47); revision++; ShowWindow(completion,SW_HIDE);
        set_theme(app,options.theme); highlight(); redraw(); return TRUE;
    }
    case IDCANCEL: EndDialog(w,IDCANCEL); return TRUE;
    }
    return dialog_colors(msg,wp);
}
void startup_preferences(void) {
    preferences(0); grid=(int)options.gridSize;
    set_theme(app,options.theme);
    if(options.updates) SetTimer(frame,60,4000,NULL);
}
/* Use the actual control rectangle to stay aligned at fractional DPIs.
   The icon alpha blends onto the same brush as the rest of the dialog. */
static void about_art(HWND w,DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    int saved=SaveDC(dc);
    RECT bounds=item->rcItem;
    int width=bounds.right,height=bounds.bottom;
    int x=width/20,unit=height/10,n=height*39/100;
    int dark=GetRValue(panel)<128;
    COLORREF green=dark?RGB(63,218,178):RGB(0,123,96);
    SetDCBrushColor(dc,panel); FillRect(dc,&bounds,GetStockObject(DC_BRUSH));
    SetBkMode(dc,TRANSPARENT);
    HICON mark=LoadImageW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(101),IMAGE_ICON,n,n,0);
    if(mark) { DrawIconEx(dc,x-unit/4,unit/3,mark,n,n,0,NULL,DI_NORMAL); DestroyIcon(mark); }
    HFONT large=CreateFontW(-height*13/100,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    HFONT body=(HFONT)SendMessageW(w,WM_GETFONT,0,0);
    int left=x+n+unit/4;
    RECT titleRect={left,unit/2,width-x,unit*2+unit/3};
    SelectObject(dc,large); SetTextColor(dc,ink);
    DrawTextW(dc,L"VisualC",-1,&titleRect,DT_SINGLELINE|DT_VCENTER);
    SelectObject(dc,body); DeleteObject(large);
    RECT sub={left,unit*2+unit/6,width-x,3*unit};
    SetTextColor(dc,muted);
    DrawTextW(dc,L"Visual form designer and native C development",-1,&sub,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    sub.top=unit*3; sub.bottom=unit*4;
    SetTextColor(dc,green);
    DrawTextW(dc,L"Version " VC_VERSION_W L"   ·   Windows x64   ·   C17",-1,&sub,DT_SINGLELINE|DT_VCENTER);
    RECT card={x,unit*5,width-x,height-unit/2};
    SetDCBrushColor(dc,back); SetDCPenColor(dc,line);
    SelectObject(dc,GetStockObject(DC_BRUSH)); SelectObject(dc,GetStockObject(DC_PEN));
    RoundRect(dc,card.left,card.top,card.right,card.bottom,unit/2,unit/2);
    PCWSTR names[]={L"Developer",L"Build",L"Code analysis",L"LLVM license"};
    PCWSTR values[]={L"Wimukthi Bandara",VC_WIDEN(__DATE__) L"   ·   " VC_WIDEN(__TIME__),
        L"LLVM libclang 18.1.1",L"Apache 2.0 with LLVM exceptions"};
    for(int i=0;i<4;i++) {
        int y=card.top+unit/4+i*unit;
        RECT row={card.left+unit/2,y,card.left+width/4,y+unit};
        SetTextColor(dc,muted);
        DrawTextW(dc,names[i],-1,&row,DT_SINGLELINE|DT_VCENTER);
        row.left=row.right; row.right=card.right-unit/3;
        SetTextColor(dc,ink);
        DrawTextW(dc,values[i],-1,&row,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    }
    RestoreDC(dc,saved);
}
static INT_PTR CALLBACK about_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_INITDIALOG) {
        SetDlgItemTextW(w,401,L"VisualC " VC_VERSION_W L" by Wimukthi Bandara. Native C17 IDE. LLVM libclang 18.1.1.");
        CheckDlgButton(w,404,options.updates?BST_CHECKED:BST_UNCHECKED);
        SetPropW(GetDlgItem(w,406),L"VisualC.Primary",(HANDLE)1);
        theme_window(w); return TRUE;
    }
    if(msg==WM_DRAWITEM && wp==401) { about_art(w,(DRAWITEMSTRUCT *)lp); return TRUE; }
    if(msg==WM_COMMAND) switch(LOWORD(wp)) {
    case 404: options.updates=IsDlgButtonChecked(w,404)==BST_CHECKED; preferences(1); return TRUE;
    case 405: ShellExecuteW(w,L"open",L"https://github.com/Wimukthi/VisualC",NULL,NULL,SW_SHOWNORMAL); return TRUE;
    case 406: EndDialog(w,IDOK); check_updates(1); return TRUE;
    case IDOK: case IDCANCEL: EndDialog(w,IDOK); return TRUE;
    }
    return dialog_colors(msg,wp);
}
static INT_PTR CALLBACK settings_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_INITDIALOG) {
        theme_window(w);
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
