/* Help that appears when the pointer rests on something painted. The
   painted parts are not windows, so each surface reports what is below the
   pointer and one timer shows the text. */
static HWND tipWindow,tipOwner;
static PCWSTR tipText;
static int tipKey=-1;
static TTTOOLINFOW tip_info(void) {
    TTTOOLINFOW t={sizeof t,TTF_TRACK|TTF_ABSOLUTE|TTF_TRANSPARENT,frame,1}; return t;
}
static void hide_tip(void) {
    KillTimer(frame,61); tipKey=-1; tipOwner=NULL;
    if(tipWindow && IsWindowVisible(tipWindow)) { TTTOOLINFOW t=tip_info(); SendMessageW(tipWindow,TTM_TRACKACTIVATE,FALSE,(LPARAM)&t); }
}
/* The key identifies the item. The text must stay valid while it shows. */
static void hover_tip(HWND w,PCWSTR text,int key) {
    if(w==tipOwner && key==tipKey) return;
    hide_tip();
    TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,w,0}; TrackMouseEvent(&track);
    tipOwner=w; tipKey=key; tipText=text;
    if(text && *text && (options.tips || w==app->source)) SetTimer(frame,61,650,NULL);
}
static void place_tip(POINT p) {
    RECT r;
    if(!tipWindow) {
        tipWindow=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TRANSPARENT,TOOLTIPS_CLASSW,NULL,WS_POPUP|TTS_NOPREFIX|TTS_ALWAYSTIP,0,0,0,0,frame,NULL,GetModuleHandleW(NULL),NULL);
        TTTOOLINFOW t=tip_info(); t.lpszText=(wchar_t *)L""; SendMessageW(tipWindow,TTM_ADDTOOLW,0,(LPARAM)&t);
    }
    theme_window(tipWindow); SetWindowTheme(tipWindow,GetRValue(panel)<128?L"DarkMode_Explorer":NULL,NULL);
    SendMessageW(tipWindow,WM_SETFONT,(WPARAM)ui,0); SendMessageW(tipWindow,TTM_SETMARGIN,0,(LPARAM)&(RECT){dip(6),dip(5),dip(6),dip(5)});
    SendMessageW(tipWindow,TTM_SETMAXTIPWIDTH,0,dip(420));
    TTTOOLINFOW t=tip_info(); t.lpszText=(wchar_t *)tipText;
    SendMessageW(tipWindow,TTM_UPDATETIPTEXTW,0,(LPARAM)&t);
    DWORD size=(DWORD)SendMessageW(tipWindow,TTM_GETBUBBLESIZE,0,(LPARAM)&t);
    MONITORINFO m={sizeof m}; GetMonitorInfoW(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&m); r=m.rcWork;
    int x=min(p.x+dip(14),r.right-LOWORD(size)),y=p.y+dip(22);
    if(y+HIWORD(size)>r.bottom) y=p.y-HIWORD(size)-dip(8);
    SendMessageW(tipWindow,TTM_TRACKPOSITION,0,MAKELPARAM(x,y));
    SendMessageW(tipWindow,TTM_TRACKACTIVATE,TRUE,(LPARAM)&t);
}
static void show_tip(void) {
    POINT p; KillTimer(frame,61);
    if(tipOwner && GetCursorPos(&p) && WindowFromPoint(p)==tipOwner) place_tip(p);
}
