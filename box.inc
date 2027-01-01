/* One message box for VisualC and every program it builds. It follows the
   light or dark theme, sizes itself to its text and can ask for a line of
   text. High contrast keeps the standard Windows message box. */
typedef struct {
    PCWSTR text,title,start; UINT flags; wchar_t **answer;
    HFONT font; HICON icon; COLORREF ink,page,strip,line,button,accent; int dark,footer,unit;
} Box;
enum { BOX_TEXT=100, BOX_ANSWER };
int vc_look; /* 0 light, 1 dark, 2 high contrast. Set with the palette. */
static LRESULT CALLBACK box_button(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    Box *b=(Box *)data;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(c,box_button,id);
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_PAINT || msg==WM_PRINTCLIENT) {
        PAINTSTRUCT ps; RECT r; wchar_t s[32]; HDC dc=msg==WM_PAINT?BeginPaint(c,&ps):(HDC)wp;
        int saved=SaveDC(dc),round=b->unit/2;
        int main=GetPropW(c,L"VCMain")!=NULL,focus=GetFocus()==c,down=(int)SendMessageW(c,BM_GETSTATE,0,0)&BST_PUSHED;
        GetClientRect(c,&r); GetWindowTextW(c,s,32);
        SelectObject(dc,GetStockObject(DC_BRUSH)); SelectObject(dc,GetStockObject(DC_PEN));
        SetDCBrushColor(dc,b->strip); FillRect(dc,&r,GetStockObject(DC_BRUSH));
        COLORREF fill=main?RGB(26,104,213):b->button;
        if(down) fill=RGB(GetRValue(fill)*4/5,GetGValue(fill)*4/5,GetBValue(fill)*4/5);
        SetDCBrushColor(dc,fill); SetDCPenColor(dc,focus?b->accent:main?fill:b->line);
        RoundRect(dc,0,0,r.right,r.bottom,round,round);
        SelectObject(dc,b->font); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,main?RGB(255,255,255):b->ink);
        DrawTextW(dc,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|(SendMessageW(c,WM_QUERYUISTATE,0,0)&UISF_HIDEACCEL?DT_HIDEPREFIX:0));
        RestoreDC(dc,saved);
        if(msg==WM_PAINT) EndPaint(c,&ps);
        return 0;
    }
    if(msg==BM_SETSTATE || msg==BM_SETSTYLE || msg==WM_SETFOCUS || msg==WM_KILLFOCUS || msg==WM_UPDATEUISTATE) {
        LRESULT result=DefSubclassProc(c,msg,wp,lp); InvalidateRect(c,NULL,FALSE); return result;
    }
    return DefSubclassProc(c,msg,wp,lp);
}
static const struct { int count,id[3]; PCWSTR text[3]; } boxButtons[]={
    {1,{IDOK},{L"OK"}},{2,{IDOK,IDCANCEL},{L"OK",L"Cancel"}},{3,{IDABORT,IDRETRY,IDIGNORE},{L"&Abort",L"&Retry",L"&Ignore"}},
    {3,{IDYES,IDNO,IDCANCEL},{L"&Yes",L"&No",L"Cancel"}},{2,{IDYES,IDNO},{L"&Yes",L"&No"}},{2,{IDRETRY,IDCANCEL},{L"&Retry",L"Cancel"}}
};
static void box_open(HWND w,Box *b) {
    int u=(int)GetDpiForWindow(w),type=b->flags&MB_TYPEMASK,n=boxButtons[type].count;
#define U(x) MulDiv(x,u,96)
    HINSTANCE self=GetModuleHandleW(NULL);
    HMONITOR monitor=MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST); MONITORINFO area={sizeof area};
    GetMonitorInfoW(monitor,&area); b->unit=U(16);
    b->font=CreateFontW(-U(15),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    PCWSTR sign=NULL;
    switch(b->flags&MB_ICONMASK) {
    case MB_ICONERROR: sign=IDI_ERROR; break; case MB_ICONQUESTION: sign=IDI_QUESTION; break;
    case MB_ICONWARNING: sign=IDI_WARNING; break; case MB_ICONINFORMATION: sign=IDI_INFORMATION; break;
    }
    if(sign) LoadIconWithScaleDown(NULL,sign,U(36),U(36),&b->icon);
    int left=U(sign?78:24),widest=U(b->answer?420:440),least=b->answer?widest:max(U(200),n*U(104)+U(24)-left);
    RECT r={0,0,widest,0}; HDC dc=GetDC(w); HGDIOBJ old=SelectObject(dc,b->font);
    DrawTextW(dc,b->text,-1,&r,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX|DT_EXPANDTABS);
    SelectObject(dc,old); ReleaseDC(w,dc);
    int tallest=(area.rcWork.bottom-area.rcWork.top)*3/5,scroll=r.bottom>tallest;
    int tw=max(least,min(r.right,widest))+(scroll?U(24):0),th=min(r.bottom,tallest);
    int top=U(24)+(sign && th<U(36)?(U(36)-th)/2:0),bottom=max(top+th,sign?U(60):0);
    HWND text=scroll?CreateWindowExW(0,L"EDIT",b->text,WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_TABSTOP|ES_MULTILINE|ES_READONLY,left,top,tw,th,w,(HMENU)BOX_TEXT,self,NULL):
        CreateWindowExW(0,L"STATIC",b->text,WS_CHILD|WS_VISIBLE|SS_NOPREFIX,left,top,tw,th,w,(HMENU)BOX_TEXT,self,NULL);
    SendMessageW(text,WM_SETFONT,(WPARAM)b->font,0);
    if(b->dark) SetWindowTheme(text,L"DarkMode_Explorer",NULL);
    HWND focus=NULL;
    if(b->answer) {
        /* A plain border window leaves room around the text. */
        focus=CreateWindowExW(0,L"EDIT",b->start,WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,left+U(8),bottom+U(19),tw-U(16),U(22),w,(HMENU)BOX_ANSWER,self,NULL);
        SendMessageW(focus,WM_SETFONT,(WPARAM)b->font,0); SendMessageW(focus,EM_SETLIMITTEXT,32000,0); SendMessageW(focus,EM_SETSEL,0,-1);
        bottom+=U(46);
    }
    b->footer=bottom+U(24);
    int width=left+tw+U(24),height=b->footer+U(60),pick=b->flags&MB_DEFBUTTON2?1:b->flags&MB_DEFBUTTON3?2:0;
    for(int i=0;i<n;i++) {
        int chosen=i==min(pick,n-1);
        HWND c=CreateWindowExW(0,L"BUTTON",boxButtons[type].text[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|(chosen?BS_DEFPUSHBUTTON:BS_PUSHBUTTON),
            width-U(16)-(n-i)*U(104)+U(8),b->footer+U(14),U(96),U(32),w,(HMENU)(INT_PTR)boxButtons[type].id[i],self,NULL);
        SendMessageW(c,WM_SETFONT,(WPARAM)b->font,0);
        SetWindowSubclass(c,box_button,1,(DWORD_PTR)b);
        if(chosen) { SetPropW(c,L"VCMain",(HANDLE)1); SendMessageW(w,DM_SETDEFID,boxButtons[type].id[i],0); if(!focus) focus=c; }
    }
    if(type==MB_YESNO || type==MB_ABORTRETRYIGNORE) EnableMenuItem(GetSystemMenu(w,FALSE),SC_CLOSE,MF_BYCOMMAND|MF_GRAYED);
    BOOL dark=b->dark; DwmSetWindowAttribute(w,DWMWA_USE_IMMERSIVE_DARK_MODE,&dark,sizeof dark);
    RECT frameSize={0,0,width,height},at=area.rcWork; HWND owner=GetWindow(w,GW_OWNER);
    AdjustWindowRectExForDpi(&frameSize,(DWORD)GetWindowLongPtrW(w,GWL_STYLE),FALSE,(DWORD)GetWindowLongPtrW(w,GWL_EXSTYLE),(UINT)u);
    if(owner && !IsIconic(owner) && IsWindowVisible(owner)) GetWindowRect(owner,&at);
    width=frameSize.right-frameSize.left; height=frameSize.bottom-frameSize.top;
    SetWindowPos(w,NULL,max(area.rcWork.left,min((at.left+at.right-width)/2,area.rcWork.right-width)),
        max(area.rcWork.top,min((at.top+at.bottom-height)/2,area.rcWork.bottom-height)),width,height,SWP_NOZORDER);
    SetFocus(focus);
    if(!owner) SetForegroundWindow(w);
    if(!b->answer) MessageBeep(b->flags&MB_ICONMASK);
}
static INT_PTR CALLBACK box_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    Box *b=(Box *)GetWindowLongPtrW(w,DWLP_USER);
    if(msg==WM_INITDIALOG) {
        b=(Box *)lp; SetWindowLongPtrW(w,DWLP_USER,lp);
        SetWindowTextW(w,b->title); box_open(w,b); return FALSE;
    }
    if(!b) return FALSE;
    int u=(int)GetDpiForWindow(w),type=b->flags&MB_TYPEMASK;
    switch(msg) {
    case WM_ERASEBKGND: {
        HDC dc=(HDC)wp; RECT r; GetClientRect(w,&r); RECT page=r,strip=r; page.bottom=strip.top=b->footer;
        int saved=SaveDC(dc);
        SetDCBrushColor(dc,b->page); FillRect(dc,&page,GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc,b->strip); FillRect(dc,&strip,GetStockObject(DC_BRUSH));
        strip.bottom=strip.top+1; SetDCBrushColor(dc,b->line); FillRect(dc,&strip,GetStockObject(DC_BRUSH));
        if(b->icon) DrawIconEx(dc,U(24),U(24),b->icon,U(36),U(36),0,NULL,DI_NORMAL);
        HWND edit=GetDlgItem(w,BOX_ANSWER);
        if(edit) {
            GetWindowRect(edit,&r); MapWindowPoints(NULL,w,(POINT *)&r,2); InflateRect(&r,U(8),U(5));
            SelectObject(dc,GetStockObject(DC_BRUSH)); SelectObject(dc,GetStockObject(DC_PEN));
            SetDCBrushColor(dc,b->dark?RGB(18,21,27):RGB(255,255,255)); SetDCPenColor(dc,b->accent);
            RoundRect(dc,r.left,r.top,r.right,r.bottom,U(8),U(8));
        }
        RestoreDC(dc,saved); return TRUE;
    }
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: {
        COLORREF fill=GetDlgCtrlID((HWND)lp)==BOX_ANSWER?(b->dark?RGB(18,21,27):RGB(255,255,255)):b->page;
        SetTextColor((HDC)wp,b->ink); SetBkColor((HDC)wp,fill); SetDCBrushColor((HDC)wp,fill);
        return (INT_PTR)GetStockObject(DC_BRUSH);
    }
    case WM_COMMAND: {
        int id=LOWORD(wp),known=0;
        if(HIWORD(wp)) return FALSE;
        for(int i=0;i<boxButtons[type].count;i++) known|=boxButtons[type].id[i]==id;
        if(type==MB_OK && id==IDCANCEL) { id=IDOK; known=1; }
        if(!known) return FALSE;
        if(b->answer && id==IDOK) {
            HWND edit=GetDlgItem(w,BOX_ANSWER); int n=GetWindowTextLengthW(edit);
            if((*b->answer=calloc((size_t)n+1,sizeof(wchar_t)))!=NULL) GetWindowTextW(edit,*b->answer,n+1);
        }
        EndDialog(w,id); return TRUE;
    }
    case WM_DESTROY:
        if(b->font) DeleteObject(b->font);
        if(b->icon) DestroyIcon(b->icon);
        return FALSE;
    }
    return FALSE;
}
/* The answer is allocated only when it was confirmed. The caller frees it. */
int vc_box(HWND owner,PCWSTR text,PCWSTR title,UINT flags,PCWSTR start,wchar_t **answer) {
    struct { DLGTEMPLATE d; WORD menu,cls,title,room; } t={{DS_MODALFRAME|WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN,0,0,0,0,100,50},0,0,0,0};
    if(!answer && (vc_look==2 || (flags&MB_TYPEMASK)>MB_RETRYCANCEL)) return MessageBoxW(owner,text,title,flags);
    int dark=vc_look==1;
    Box b={.text=text,.title=title,.start=start,.flags=flags,.answer=answer,.dark=dark};
    b.ink=dark?RGB(233,238,247):RGB(26,34,48); b.page=dark?RGB(33,37,45):RGB(255,255,255); b.strip=dark?RGB(28,31,38):RGB(241,244,249);
    b.line=dark?RGB(60,67,80):RGB(208,216,228); b.button=dark?RGB(49,55,67):RGB(255,255,255); b.accent=dark?RGB(125,203,255):RGB(0,83,165);
    INT_PTR result=DialogBoxIndirectParamW(GetModuleHandleW(NULL),&t.d,owner,box_proc,(LPARAM)&b);
    return result<1?IDCANCEL:(int)result;
}
#undef U
