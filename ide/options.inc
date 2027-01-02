/* The Settings window. Its form holds the page list and the buttons. The
   rows of a page are created from options.def when the page opens. */
enum { ROW_ID=900, WELL_ID=960, SAMPLE_ID=975, SCHEME_ID=976, FACE_ID=977, OPTION_ROOM=400 };
static Options draft;
static int optionPage;
static HFONT optionNote,optionHead;
static int page_of_row(int i) { int page=-1; while(i>=0) page+=optionRows[i--].kind==OPTION_PAGE; return page; }
static HWND option_child(HWND w,PCWSTR cls,PCWSTR text,DWORD style,int id,int x,int y,int width,int height) {
    HWND c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,width,height,w,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    SendMessageW(c,WM_SETFONT,(WPARAM)SendMessageW(w,WM_GETFONT,0,0),0); return c;
}
static int option_note(HWND w,PCWSTR text,int x,int y,int width) {
    RECT r={0,0,width,0}; HDC dc=GetDC(w); HGDIOBJ old=SelectObject(dc,optionNote);
    DrawTextW(dc,text,-1,&r,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX); SelectObject(dc,old); ReleaseDC(w,dc);
    HWND c=option_child(w,L"STATIC",text,SS_NOPREFIX,ROW_ID+59,x,y,width,r.bottom);
    SendMessageW(c,WM_SETFONT,(WPARAM)optionNote,0); SetPropW(c,L"VCQuiet",(HANDLE)1);
    return r.bottom;
}
static int CALLBACK fixed_font(const LOGFONTW *f,const TEXTMETRICW *t,DWORD kind,LPARAM list) {
    (void)t; (void)kind;
    if((f->lfPitchAndFamily&3)==FIXED_PITCH && *f->lfFaceName!='@' && f->lfCharSet!=SYMBOL_CHARSET && SendMessageW((HWND)list,CB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)f->lfFaceName)==CB_ERR)
        SendMessageW((HWND)list,CB_ADDSTRING,0,(LPARAM)f->lfFaceName);
    return 1;
}
static void sample_palette(COLORREF *out) { palette_of(&draft,GetRValue(panel)<128,back,ink,out); }
static void collect_options(HWND w) {
    for(int i=0;i<(int)_countof(optionRows);i++) {
        HWND c=GetDlgItem(w,ROW_ID+i); if(!c) continue;
        const OptionRow *r=optionRows+i;
        if(r->kind==OPTION_SWITCH) *option_at(&draft,r)=SendMessageW(c,BM_GETCHECK,0,0)==BST_CHECKED;
        else { int pick=(int)SendMessageW(c,CB_GETCURSEL,0,0); if(pick>=0) *option_at(&draft,r)=r->low+(DWORD)pick; }
    }
    HWND face=GetDlgItem(w,FACE_ID); int pick=face?(int)SendMessageW(face,CB_GETCURSEL,0,0):-1;
    if(pick>=0 && SendMessageW(face,CB_GETLBTEXTLEN,(WPARAM)pick,0)<32) SendMessageW(face,CB_GETLBTEXT,(WPARAM)pick,(LPARAM)draft.face);
}
static int optionBottom; /* How tall the page is, for the tests. */
static int logical_in(HWND w,int n) { return MulDiv(n,96,(int)GetDpiForWindow(w)); }
static void show_options(HWND w,int page) {
    HWND list=GetDlgItem(w,301); RECT r,all; int number=0;
    SendMessageW(w,WM_SETREDRAW,FALSE,0);
    for(int id=ROW_ID;id<1000;id++) for(HWND c;(c=GetDlgItem(w,id))!=NULL;) DestroyWindow(c);
    GetWindowRect(list,&r); MapWindowPoints(NULL,w,(POINT *)&r,2); GetClientRect(w,&all);
    int x=r.right+dress_dip(w,22),y=r.top,width=all.right-x-dress_dip(w,18),field=dress_dip(w,210),line1=dress_dip(w,24);
    optionPage=page;
    for(int i=0;i<(int)_countof(optionRows);i++) {
        const OptionRow *o=optionRows+i;
        if(page_of_row(i)!=page) continue;
        if(o->kind==OPTION_PAGE) {
            HWND c=option_child(w,L"STATIC",o->label,SS_NOPREFIX,ROW_ID+59,x,y,width,dress_dip(w,26));
            SendMessageW(c,WM_SETFONT,(WPARAM)optionHead,0); y+=dress_dip(w,27);
            y+=option_note(w,o->help,x,y,width)+dress_dip(w,14);
            if(!wcscmp(o->name,L"Code editor")) {
                option_child(w,L"STATIC",L"Font",SS_NOPREFIX,ROW_ID+59,x,y+dress_dip(w,3),width-field,dress_dip(w,21));
                HWND face=option_child(w,L"COMBOBOX",L"Font",CBS_DROPDOWNLIST|CBS_SORT|WS_VSCROLL|WS_TABSTOP,FACE_ID,x+width-field,y,field,dress_dip(w,360));
                HDC dc=GetDC(w); LOGFONTW any={0}; any.lfCharSet=DEFAULT_CHARSET; EnumFontFamiliesExW(dc,&any,fixed_font,(LPARAM)face,0); ReleaseDC(w,dc);
                if(SendMessageW(face,CB_SELECTSTRING,(WPARAM)-1,(LPARAM)draft.face)==CB_ERR) SendMessageW(face,CB_SETCURSEL,(WPARAM)SendMessageW(face,CB_ADDSTRING,0,(LPARAM)draft.face),0);
                y+=line1+dress_dip(w,2); y+=option_note(w,L"The typeface of the code. Only fonts with equally wide letters are listed.",x,y,width-field-dress_dip(w,16))+dress_dip(w,11);
            }
            if(!wcscmp(o->name,L"Colors")) {
                option_child(w,L"STATIC",L"Color scheme",SS_NOPREFIX,ROW_ID+59,x,y+dress_dip(w,3),width-field,dress_dip(w,21));
                HWND c2=option_child(w,L"COMBOBOX",L"Color scheme",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,SCHEME_ID,x+width-field,y,field,dress_dip(w,400));
                SendMessageW(c2,CB_ADDSTRING,0,(LPARAM)L"Follow the theme");
                for(size_t k=0;k<_countof(schemes);k++) SendMessageW(c2,CB_ADDSTRING,0,(LPARAM)schemes[k].name);
                SendMessageW(c2,CB_ADDSTRING,0,(LPARAM)L"My own colors"); SendMessageW(c2,CB_SETCURSEL,draft.scheme,0);
                y+=line1+dress_dip(w,2); y+=option_note(w,L"Choose a scheme, or click a color below to make your own.",x,y,width-field-dress_dip(w,16))+dress_dip(w,11);
                for(int k=0;k<CODE_COLORS;k++) option_child(w,L"BUTTON",colorNames[k],BS_OWNERDRAW|WS_TABSTOP,WELL_ID+k,
                    x+(k&1)*(width/2),y+(k/2)*dress_dip(w,34),width/2-dress_dip(w,10),dress_dip(w,28));
                y+=4*dress_dip(w,34)+dress_dip(w,8);
                option_child(w,L"STATIC",L"",SS_OWNERDRAW,SAMPLE_ID,x,y,width,dress_dip(w,148)); y+=dress_dip(w,162);
            }
            continue;
        }
        DWORD v=*option_at(&draft,o);
        if(o->kind==OPTION_SWITCH) {
            HWND c=option_child(w,L"BUTTON",o->label,BS_AUTOCHECKBOX|WS_TABSTOP,ROW_ID+i,x,y,width,line1);
            SendMessageW(c,BM_SETCHECK,v?BST_CHECKED:BST_UNCHECKED,0);
            y+=line1+dress_dip(w,1); y+=option_note(w,o->help,x+dress_dip(w,23),y,width-dress_dip(w,23))+dress_dip(w,11);
            continue;
        }
        option_child(w,L"STATIC",o->label,SS_NOPREFIX,ROW_ID+59,x,y+dress_dip(w,3),width-field,dress_dip(w,21));
        HWND c=option_child(w,L"COMBOBOX",o->label,CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,ROW_ID+i,x+width-field,y,field,dress_dip(w,320));
        if(o->kind==OPTION_PICK) {
            wchar_t words[300],*ctx; wcscpy_s(words,300,o->words);
            for(wchar_t *p=wcstok_s(words,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx)) SendMessageW(c,CB_ADDSTRING,0,(LPARAM)p);
        } else for(DWORD k=o->low;k<=o->high;k++) { wchar_t s[40]; swprintf_s(s,40,L"%lu %s",k,k==1 && !wcscmp(o->words,L"spaces")?L"space":o->words); SendMessageW(c,CB_ADDSTRING,0,(LPARAM)s); }
        SendMessageW(c,CB_SETCURSEL,v-o->low,0);
        y+=line1+dress_dip(w,2); y+=option_note(w,o->help,x,y,width-field-dress_dip(w,16))+dress_dip(w,11);
    }
    for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        wchar_t cls[20]; GetClassNameW(c,cls,20); int id=GetDlgCtrlID(c);
        if(id>=ROW_ID && id<1000 && !_wcsicmp(cls,L"ComboBox")) SendMessageW(c,CB_SETITEMHEIGHT,(WPARAM)-1,dress_dip(w,21));
        (void)number;
    }
    /* The window is as tall as the page needs, and the list follows. */
    int rows_=(int)SendMessageW(list,LB_GETCOUNT,0,0)*dress_dip(w,30)+dress_dip(w,6),bottom=max(y,r.top+rows_),foot=bottom+dress_dip(w,18),shift; RECT ok,win; DWORD_PTR dressed=0;
    GetWindowRect(GetDlgItem(w,IDOK),&ok); MapWindowPoints(NULL,w,(POINT *)&ok,2); shift=foot-ok.top;
    SetWindowPos(list,NULL,0,0,r.right-r.left,bottom-r.top,SWP_NOMOVE|SWP_NOZORDER);
    for(int i=0;i<3;i++) { HWND c=GetDlgItem(w,i==0?312:i==1?IDOK:IDCANCEL); RECT b; GetWindowRect(c,&b); MapWindowPoints(NULL,w,(POINT *)&b,2); SetWindowPos(c,NULL,b.left,foot,0,0,SWP_NOSIZE|SWP_NOZORDER); }
    if(GetWindowSubclass(w,dress_proc,1,&dressed)) ((Dress *)dressed)->footer=foot-dress_dip(w,11);
    if(shift) {
        MONITORINFO screen={sizeof screen}; GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&screen); GetWindowRect(w,&win); win.bottom+=shift;
        SetWindowPos(w,NULL,win.left,max(screen.rcWork.top,min(win.top,screen.rcWork.bottom-(win.bottom-win.top))),win.right-win.left,win.bottom-win.top,SWP_NOZORDER);
    }
    optionBottom=logical_in(w,y-r.top);
    SendMessageW(w,WM_SETREDRAW,TRUE,0); theme_window(w);
    RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
static void draw_well(const DRAWITEMSTRUCT *d) {
    COLORREF p[CODE_COLORS]; int k=(int)d->CtlID-WELL_ID; HDC dc=d->hDC; RECT r=d->rcItem; int saved=SaveDC(dc),h=r.bottom;
    sample_palette(p); SetDCBrushColor(dc,d->itemState&ODS_FOCUS?tile:panel); FillRect(dc,&r,GetStockObject(DC_BRUSH));
    SelectObject(dc,GetStockObject(DC_BRUSH)); SelectObject(dc,GetStockObject(DC_PEN));
    smooth_round(dc,2,h/8,h*3/2-2,h-h/8-h/8,h/4,p[k],d->itemState&ODS_FOCUS?blue:muted,1);
    r.left=h*3/2+h/3; SetBkMode(dc,TRANSPARENT); SetTextColor(dc,ink); SelectObject(dc,(HFONT)SendMessageW(d->hwndItem,WM_GETFONT,0,0));
    DrawTextW(dc,colorNames[k],-1,&r,DT_SINGLELINE|DT_VCENTER); RestoreDC(dc,saved);
}
/* A short program in the chosen font and colors. */
static void draw_sample(HWND w,const DRAWITEMSTRUCT *d) {
    static const struct { int color; PCWSTR text; } parts[]={{CODE_DIRECTIVE,L"#include "},{CODE_STRING,L"\"vc.h\""},{-1,NULL},
        {CODE_COMMENT,L"/* Runs when the button is pressed. */"},{-1,NULL},{CODE_KEYWORD,L"void "},{CODE_CALL,L"greet_click"},{CODE_TEXT,L"("},{CODE_KEYWORD,L"Main "},{CODE_TEXT,L"*form)"},{-1,NULL},{CODE_TEXT,L"{"},{-1,NULL},
        {CODE_KEYWORD,L"    int "},{CODE_TEXT,L"age = "},{CODE_NUMBER,L"42"},{CODE_TEXT,L";"},{-1,NULL},{CODE_CALL,L"    MsgBox"},{CODE_TEXT,L"("},{CODE_STRING,L"L\"Hello!\""},{CODE_TEXT,L", vcInformation);"},{-1,NULL},{CODE_TEXT,L"}"}};
    COLORREF p[CODE_COLORS]; HDC dc=d->hDC; RECT r=d->rcItem; int saved=SaveDC(dc),x=dress_dip(w,12),y=dress_dip(w,8),size=min(16,(int)draft.editorSize);
    sample_palette(p); SetDCBrushColor(dc,p[CODE_BACK]); FillRect(dc,&r,GetStockObject(DC_BRUSH)); SetDCBrushColor(dc,line); FrameRect(dc,&r,GetStockObject(DC_BRUSH));
    HFONT f=CreateFontW(-dress_dip(w,size),0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,draft.face); HGDIOBJ old=SelectObject(dc,f);
    SetBkMode(dc,TRANSPARENT);
    for(size_t i=0;i<_countof(parts);i++) {
        SIZE s; if(parts[i].color<0) { x=dress_dip(w,12); y+=dress_dip(w,size+3); continue; }
        SetTextColor(dc,p[draft.syntax || parts[i].color==CODE_TEXT?parts[i].color:CODE_TEXT]); TextOutW(dc,x,y,parts[i].text,(int)wcslen(parts[i].text));
        GetTextExtentPoint32W(dc,parts[i].text,(int)wcslen(parts[i].text),&s); x+=s.cx;
    }
    SelectObject(dc,old); DeleteObject(f); RestoreDC(dc,saved);
}
static void redraw_colors(HWND w) { for(int id=WELL_ID;id<=SAMPLE_ID;id++) if(GetDlgItem(w,id)) InvalidateRect(GetDlgItem(w,id),NULL,FALSE); }
static void change_color(HWND w,int k) {
    static COLORREF custom[16]; COLORREF p[CODE_COLORS]; sample_palette(p);
    CHOOSECOLORW d={sizeof d}; d.hwndOwner=w; d.lpCustColors=custom; d.Flags=CC_RGBINIT|CC_FULLOPEN; d.rgbResult=p[k];
    if(!ChooseColorW(&d)) return;
    /* The first own color starts from the scheme that was shown. */
    p[k]=d.rgbResult; draft.scheme=OWN_COLORS;
    for(int i=0;i<CODE_COLORS;i++) draft.colors[i]=(DWORD)GetRValue(p[i])<<16|(DWORD)GetGValue(p[i])<<8|GetBValue(p[i]);
    SendDlgItemMessageW(w,SCHEME_ID,CB_SETCURSEL,draft.scheme,0); redraw_colors(w);
}
/* Let every part of the window take over the present settings. */
static int optionsChanged;
static void apply_options(void) {
    grid=options.snapStart?(int)options.gridSize:1; optionsChanged=1;
    KillTimer(frame,45); KillTimer(frame,47); revision++; ShowWindow(completion,SW_HIDE);
    if(!options.diagnostics) { forget_problems(); }
    if(!options.tips) hide_tip();
    set_theme(app,(int)options.theme); arrange(); highlight(); nav_soon(); redraw();
    if(view && options.diagnostics) SetTimer(frame,47,50,NULL);
}
static INT_PTR CALLBACK options_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(103,wp,lp)) return TRUE;
    switch(msg) {
    case WM_INITDIALOG:
        draft=options; optionNote=dress_font(w,13,400); optionHead=dress_font(w,18,600);
        SendDlgItemMessageW(w,301,LB_RESETCONTENT,0,0);
        for(size_t i=0;i<_countof(optionRows);i++) if(optionRows[i].kind==OPTION_PAGE) SendDlgItemMessageW(w,301,LB_ADDSTRING,0,(LPARAM)optionRows[i].label);
        SendDlgItemMessageW(w,301,LB_SETITEMHEIGHT,0,dress_dip(w,30));
        dress(w,L"Settings",L"Make VisualC look and work the way you like. Changes apply when you press OK.");
        SendDlgItemMessageW(w,301,LB_SETCURSEL,(WPARAM)optionPage,0); show_options(w,optionPage);
        SetFocus(GetDlgItem(w,301)); return FALSE;
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *d=(const DRAWITEMSTRUCT *)lp;
        if(d->CtlID==SAMPLE_ID) { draw_sample(w,d); return TRUE; }
        if(d->CtlID>=WELL_ID && d->CtlID<WELL_ID+CODE_COLORS) { draw_well(d); return TRUE; }
        return FALSE;
    }
    case WM_DESTROY: DeleteObject(optionNote); DeleteObject(optionHead); return FALSE;
    case WM_COMMAND: {
        int id=LOWORD(wp);
        if(id==301 && HIWORD(wp)==LBN_SELCHANGE) { collect_options(w); show_options(w,(int)SendDlgItemMessageW(w,301,LB_GETCURSEL,0,0)); return TRUE; }
        if(id==SCHEME_ID && HIWORD(wp)==CBN_SELCHANGE) { draft.scheme=(DWORD)SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0); redraw_colors(w); return TRUE; }
        if(id>=WELL_ID && id<WELL_ID+CODE_COLORS && HIWORD(wp)==BN_CLICKED) { change_color(w,id-WELL_ID); return TRUE; }
        if(id>=ROW_ID && id<WELL_ID) { collect_options(w); redraw_colors(w); return TRUE; }
        if(id==312) { draft=defaults; show_options(w,optionPage); return TRUE; }
        if(id==IDOK) { collect_options(w); clean_options(&draft); options=draft; preferences(1); EndDialog(w,IDOK); apply_options(); return TRUE; }
        if(id==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
        return FALSE;
    }
    }
    return dialog_colors(msg,wp);
}
