/* Give a designer form the finished look of a dialog: a header with a title
   and one line of help, ruled section headings, a footer and a highlighted
   main button. The form itself only describes the fields. */
typedef struct { PCWSTR title,text; HFONT large,plain,heads; int header,footer; } Dress;
static int dress_dip(HWND w,int n) { return MulDiv(n,(int)GetDpiForWindow(w),96); }
static int section_label(PCWSTR s) {
    int n=0; while(s[n]>='A' && s[n]<='Z') n++;
    return n>3;
}
static LRESULT CALLBACK dress_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    Dress *d=(Dress *)data;
    switch(msg) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(w,dress_proc,id);
        DeleteObject(d->large); DeleteObject(d->plain); DeleteObject(d->heads); free(d); break;
    case WM_ERASEBKGND: {
        HDC dc=(HDC)wp; RECT r; GetClientRect(w,&r); int saved=SaveDC(dc);
        HBRUSH brush=GetStockObject(DC_BRUSH); RECT part=r;
        SetDCBrushColor(dc,panel); FillRect(dc,&r,brush);
        part.bottom=d->header; SetDCBrushColor(dc,blend(tile,panel,55)); FillRect(dc,&part,brush);
        part.right=dress_dip(w,4); SetDCBrushColor(dc,blue); FillRect(dc,&part,brush);
        SetBkMode(dc,TRANSPARENT);
        part=(RECT){dress_dip(w,24),dress_dip(w,11),r.right-dress_dip(w,20),dress_dip(w,40)};
        SelectObject(dc,d->large); SetTextColor(dc,ink); DrawTextW(dc,d->title,-1,&part,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
        part.top=dress_dip(w,39); part.bottom=dress_dip(w,61);
        SelectObject(dc,d->plain); SetTextColor(dc,muted); DrawTextW(dc,d->text,-1,&part,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
        SetDCBrushColor(dc,line);
        if(d->footer) { part=(RECT){0,d->footer,r.right,d->footer+1}; FillRect(dc,&part,brush); }
        for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) if(GetPropW(c,L"VCSection")) {
            wchar_t s[120]; SIZE size; GetWindowTextW(c,s,120); GetWindowRect(c,&part); MapWindowPoints(NULL,w,(POINT *)&part,2);
            SelectObject(dc,d->heads); GetTextExtentPoint32W(dc,s,(int)wcslen(s),&size);
            int y=(part.top+part.bottom)/2; part.left+=size.cx+dress_dip(w,12); part.right=r.right-dress_dip(w,24); part.top=y; part.bottom=y+1;
            FillRect(dc,&part,brush);
        }
        RestoreDC(dc,saved); return 1;
    }
    case WM_CTLCOLORSTATIC:
        if(GetPropW((HWND)lp,L"VCSection")) {
            SetTextColor((HDC)wp,blue); SetBkColor((HDC)wp,panel); SetDCBrushColor((HDC)wp,panel);
            return (LRESULT)GetStockObject(DC_BRUSH);
        }
        if(GetPropW((HWND)lp,L"VCQuiet")) {
            SetTextColor((HDC)wp,muted); SetBkColor((HDC)wp,panel); SetDCBrushColor((HDC)wp,panel);
            return (LRESULT)GetStockObject(DC_BRUSH);
        }
        break;
    }
    return DefSubclassProc(w,msg,wp,lp);
}
/* Headings are ruled and lose the width they had, so the line can start
   right behind the words. Notes beside a field are written in a quiet color. */
static void dress_labels(HWND w,HFONT heads,int notes) {
    for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        wchar_t cls[20],s[200]; RECT r; GetClassNameW(c,cls,20);
        if(_wcsicmp(cls,L"Static") || GetPropW(c,L"VCSection")) continue;
        GetWindowTextW(c,s,200); GetWindowRect(c,&r); MapWindowPoints(NULL,w,(POINT *)&r,2);
        if(section_label(s)) {
            SIZE size; HDC dc=GetDC(c); HGDIOBJ old=SelectObject(dc,heads); GetTextExtentPoint32W(dc,s,(int)wcslen(s),&size); SelectObject(dc,old); ReleaseDC(c,dc);
            SetPropW(c,L"VCSection",(HANDLE)1); SendMessageW(c,WM_SETFONT,(WPARAM)heads,FALSE);
            SetWindowPos(c,NULL,0,0,size.cx+4,size.cy,SWP_NOMOVE|SWP_NOZORDER);
        } else if(notes && r.left>dress_dip(w,280)) SetPropW(c,L"VCQuiet",(HANDLE)1);
    }
}
static HFONT dress_font(HWND w,int size,int weight) {
    return CreateFontW(-dress_dip(w,size),0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
}
static void dress(HWND w,PCWSTR titleText,PCWSTR text) {
    Dress *d=calloc(1,sizeof *d); RECT r,ok;
    if(!d) { theme_window(w); return; }
    d->title=titleText; d->text=text; d->header=dress_dip(w,72);
    d->large=dress_font(w,20,600); d->plain=dress_font(w,14,400); d->heads=dress_font(w,13,700);
    for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        GetWindowRect(c,&r); MapWindowPoints(NULL,w,(POINT *)&r,2);
        SetWindowPos(c,NULL,r.left,r.top+d->header,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        wchar_t cls[20]; GetClassNameW(c,cls,20);
        if(!_wcsicmp(cls,L"ComboBox")) SendMessageW(c,CB_SETITEMHEIGHT,(WPARAM)-1,dress_dip(w,29));
    }
    dress_labels(w,d->heads,1);
    HWND main=GetDlgItem(w,IDOK);
    if(main) {
        SetPropW(main,L"VisualC.Primary",(HANDLE)1);
        GetWindowRect(main,&ok); MapWindowPoints(NULL,w,(POINT *)&ok,2); d->footer=ok.top-dress_dip(w,11);
    }
    GetWindowRect(w,&r);
    SetWindowPos(w,NULL,r.left,max(0,r.top-d->header/2),r.right-r.left,r.bottom-r.top+d->header,SWP_NOZORDER);
    SetWindowSubclass(w,dress_proc,1,(DWORD_PTR)d);
    theme_window(w);
}
