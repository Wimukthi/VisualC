/* Every drop-down menu passes through track_menu. Windows draws a light
   frame around menus, so the frame is painted here in the colors of the
   theme. While a menu of the menu bar is open, the bar follows the mouse. */
static HHOOK menuFrames,menuMoves;
static int menuOpen=-1,menuNext=-1;
static HWND menuSeen;
static POINT menuMouse;
static void menu_frame(HWND w,HDC dc) {
    RECT r,in; GetWindowRect(w,&r); GetClientRect(w,&in); MapWindowPoints(w,NULL,(POINT *)&in,2);
    OffsetRect(&in,-r.left,-r.top); OffsetRect(&r,-r.left,-r.top); int saved=SaveDC(dc);
    ExcludeClipRect(dc,in.left,in.top,in.right,in.bottom);
    SetDCBrushColor(dc,panel); FillRect(dc,&r,GetStockObject(DC_BRUSH)); SetDCBrushColor(dc,blend(ink,panel,30)); FrameRect(dc,&r,GetStockObject(DC_BRUSH));
    RestoreDC(dc,saved);
}
static LRESULT CALLBACK menu_window(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(w,menu_window,id); return DefSubclassProc(w,msg,wp,lp); }
    LRESULT result=DefSubclassProc(w,msg,wp,lp);
    if(msg==WM_NCPAINT) { HDC dc=GetWindowDC(w); menu_frame(w,dc); ReleaseDC(w,dc); }
    else if(msg==WM_PRINT && (lp&PRF_NONCLIENT)) menu_frame(w,(HDC)wp);
    return result;
}
static LRESULT CALLBACK menu_found(int code,WPARAM wp,LPARAM lp) {
    if(code==HC_ACTION) {
        const CWPSTRUCT *m=(const CWPSTRUCT *)lp; wchar_t cls[16];
        if(m->hwnd!=menuSeen && m->message!=WM_NCDESTROY && GetClassNameW(m->hwnd,cls,16) && !wcscmp(cls,L"#32768")) {
            menuSeen=m->hwnd; SetWindowSubclass(m->hwnd,menu_window,7,0);
            COLORREF edge=blend(ink,panel,30); DwmSetWindowAttribute(m->hwnd,34 /* border color */,&edge,sizeof edge);
        }
    }
    return CallNextHookEx(menuFrames,code,wp,lp);
}
static int menu_step(int from,int by) { return (from+by+visibleMenus)%max(1,visibleMenus); }
static LRESULT CALLBACK menu_moved(int code,WPARAM wp,LPARAM lp) {
    const MSG *m=(const MSG *)lp;
    if(code==MSGF_MENU && menuOpen>=0 && menuNext<0) {
        int next=-1;
        if(m->message==WM_MOUSEMOVE) {
            /* A move without a change of place follows each new menu. */
            POINT p=m->pt,at=p; int moved=p.x!=menuMouse.x || p.y!=menuMouse.y; menuMouse=p;
            ScreenToClient(header,&at); RECT r; GetClientRect(header,&r);
            if(moved && PtInRect(&r,at) && logical(at.y)<29) next=menu_at(logical(at.x));
        } else if(m->message==WM_KEYDOWN && (m->wParam==VK_LEFT || m->wParam==VK_RIGHT)) next=menu_step(menuOpen,m->wParam==VK_LEFT?-1:1);
        if(next>=0 && next!=menuOpen) { menuNext=next; EndMenu(); return 1; }
    }
    return CallNextHookEx(menuMoves,code,wp,lp);
}
static int track_menu(HMENU menu,UINT flags,int x,int y) {
    DWORD thread=GetCurrentThreadId(); HHOOK before=menuFrames,moves=menuMoves; menuSeen=NULL;
    menuFrames=SetWindowsHookExW(WH_CALLWNDPROC,menu_found,NULL,thread); menuMoves=SetWindowsHookExW(WH_MSGFILTER,menu_moved,NULL,thread);
    int id=TrackPopupMenu(menu,flags,x,y,0,header,NULL);
    UnhookWindowsHookEx(menuFrames); UnhookWindowsHookEx(menuMoves); menuFrames=before; menuMoves=moves; return id;
}
static void menu_open(int i) {
    GetCursorPos(&menuMouse);
    for(menuNext=i;menuNext>=0;) {
        i=menuNext; menuNext=-1; menuOpen=i; menuHot=i; InvalidateRect(header,NULL,FALSE); UpdateWindow(header);
        POINT p={dip(menu_x(i)),dip(29)}; ClientToScreen(header,&p); popup(i,p.x,p.y);
    }
    menuOpen=-1;
    /* A click on the open name only closes its menu. */
    POINT p; MSG m; GetCursorPos(&p); ScreenToClient(header,&p);
    if(logical(p.y)<30 && menu_at(logical(p.x))==i) PeekMessageW(&m,header,WM_LBUTTONDOWN,WM_LBUTTONDBLCLK,PM_REMOVE);
}
