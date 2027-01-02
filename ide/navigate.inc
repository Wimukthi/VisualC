/* Two lists above the code. The left one names the
   form, its controls and its menu. The right one holds the events of that
   object. Bold events already have code. Choosing an event goes to its
   function and writes an empty one when it is missing. */
enum { NAV_GENERAL=-2, NAV_FORM=-1, NAV_MENU=-3, NAV_ROWS=1200, NAV_BLOCK=500 };
typedef struct { int row,name,length,open,close; } Function; /* row is where the line of the name starts. */
typedef struct { wchar_t label[72],fn[64]; int type,at; } EventRow;
enum { EV_TOP, EV_FUNCTION, EV_MAIN, EV_CONTROL, EV_FORM, EV_MENU };
static Function *functions; static int functionRoom;
static EventRow navRows[NAV_ROWS];
static HWND navObject,navEvent;
static int functionCount,navCount,navChosen=NAV_GENERAL,navPinned;
static wchar_t navPin[64];
static unsigned objectSum,eventSum;
/* The search for functions runs in short turns, so a long file never holds
   up the typing. An edit only repeats the part behind it. */
static struct { const Code *of; int version,i,brace,paren,word,size,name,length,fresh; } scan;
static void scan_from(int at) { scan.i=at; scan.brace=scan.paren=scan.size=scan.length=0; scan.word=scan.name=-1; scan.fresh=!at; }
static void functions_edited(void) {
    Code *c=shown_code(); if(scan.of!=c || scan.version!=c->version-1) return;
    scan.version=c->version; if(scan.i<=c->editAt) return;
    while(functionCount && functions[functionCount-1].close>=c->editAt) functionCount--;
    scan_from(functionCount?functions[functionCount-1].close+1:0);
}
/* Returns 1 when the whole text is known. */
static int scan_functions(int ms) {
    const Code *c=shown_code(); int n=c->size,i; ULONGLONG began=GetTickCount64();
    if(scan.of!=c || scan.version!=c->version) { scan.of=c; scan.version=c->version; functionCount=0; scan_from(0); }
    int brace=scan.brace,paren=scan.paren,word=scan.word,size=scan.size,name=scan.name,length=scan.length,fresh=scan.fresh;
    for(i=scan.i;i<n;) {
        static unsigned lines_;
        wchar_t k=letter_of(c,i);
        if(k=='\r') { fresh=1; i++; if(!(++lines_&255) && GetTickCount64()-began>=(ULONGLONG)ms) break; continue; }
        if(k=='#' && fresh) { while(i<n && (letter_of(c,i)!='\r' || letter_of(c,i-1)=='\\')) i++; continue; }
        if(k!=' ' && k!='\t') fresh=0;
        if(wordch(k)) { word=i; while(i<n && wordch(letter_of(c,i))) i++; size=i-word; continue; }
        if(k=='(') { if(!brace && !paren && name<0 && word>=0) { name=word; length=size; } paren++; }
        else if(k==')') paren=max(0,paren-1);
        else if((k==';' || k=='=') && !brace && !paren) name=-1;
        else if(k=='{') {
            if(!brace && name>=0) {
                if(functionCount==functionRoom) { int room=functionRoom?2*functionRoom:256; Function *more=realloc(functions,(size_t)room*sizeof *more); if(!more) { i=n; break; } functions=more; functionRoom=room; }
                Function *f=functions+functionCount++; *f=(Function){begin_of(c,row_of(c,name)),name,min(63,length),i,INT_MAX};
            } else if(!brace) name=-1;
            brace++;
        } else if(k=='}' && brace) {
            if(!--brace) { if(name>=0 && functionCount) functions[functionCount-1].close=i; name=-1; word=-1; paren=0; }
        }
        i=skip_literal(i,n);
    }
    scan.i=i; scan.brace=brace; scan.paren=paren; scan.word=word; scan.size=size; scan.name=name; scan.length=length; scan.fresh=fresh;
    return i>=n;
}
static PCWSTR function_name(int i,wchar_t *out) { copy_text(shown_code(),functions[i].name,functions[i].name+functions[i].length,out); return out; }
static int function_named(PCWSTR s) {
    int n=(int)wcslen(s); const Code *c=shown_code(); wchar_t text[64];
    for(int i=0;i<functionCount && n;i++) if(functions[i].length==n && letter_of(c,functions[i].name)==*s && !wcscmp(function_name(i,text),s)) return i;
    return -1;
}
static int function_at(int pos) {
    int lo=0,hi=functionCount; while(lo<hi) { int mid=(lo+hi)/2; if(functions[mid].row<=pos) lo=mid+1; else hi=mid; }
    return lo && pos<=functions[lo-1].close?lo-1:-1;
}
static int navInside=-1;
static PCWSTR event_label(const SheetRow *r) {
    static const struct { size_t at; PCWSTR label; } names[]={{offsetof(Widget,focus),L"Focus"},{offsetof(Widget,leave),L"Leave"},{offsetof(Widget,twice),L"Double-click"},{offsetof(Widget,enter),L"Enter"},{offsetof(Widget,depart),L"Exit"}};
    for(size_t i=0;i<_countof(names);i++) if(names[i].at==r->at) return names[i].label;
    return L"Right-click";
}
static EventRow *nav_add(int type,int at,PCWSTR label,PCWSTR fn) {
    if(navCount>=NAV_ROWS) return navRows+NAV_ROWS-1;
    EventRow *e=navRows+navCount++;
    *e=(EventRow){.type=type,.at=at}; wcscpy_s(e->label,72,label); wcscpy_s(e->fn,64,fn);
    return e;
}
static void menu_rows(void) {
    static wchar_t text[MENU_TEXT]; wchar_t *ctx;
    wcscpy(text,doc.menu);
    for(wchar_t *row=wcstok_s(text,L"\r\n",&ctx);row;row=wcstok_s(NULL,L"\r\n",&ctx)) {
        wchar_t *arrow=wcsrchr(row,'>'),label[72]; int n=0;
        if(!arrow || (*row!=' ' && *row!='\t')) continue;
        wchar_t *fn=arrow+1+wcsspn(arrow+1,L" \t"); fn[wcscspn(fn,L" \t")]=0;
        for(wchar_t *p=row+wcsspn(row,L" \t");p<arrow && *p!='[' && n<70;p++) if(*p!='&') label[n++]=*p;
        while(n && label[n-1]==' ') n--;
        label[n]=0;
        if(wcslen(fn)<64 && *fn) nav_add(EV_MENU,0,label,fn);
    }
}
static void events_of(int object) {
    navCount=0;
    if(object==NAV_GENERAL) {
        nav_add(EV_TOP,0,L"(Declarations)",L"");
        /* Files with very many functions list the ones around the caret. */
        int from=functionCount>NAV_ROWS-2?max(0,(max(navInside,0)/NAV_BLOCK-1)*NAV_BLOCK):0;
        for(int i=from;i<functionCount && navCount<NAV_ROWS-1;i++) { wchar_t name[64]; function_name(i,name); nav_add(EV_FUNCTION,i,name,name); }
    } else if(object==NAV_MENU) menu_rows();
    else if(object==NAV_FORM) {
        nav_add(EV_FORM,(int)offsetof(Design,load),L"Load",doc.load); nav_add(EV_FORM,(int)offsetof(Design,close),L"Close",doc.close);
        nav_add(EV_FORM,(int)offsetof(Design,resize),L"Resize",doc.resize); nav_add(EV_FORM,(int)offsetof(Design,key),L"Key",doc.key);
    } else if(object<doc.count) {
        const Widget *a=doc.controls+object; int k=type_of(a->kind); wchar_t name[32];
        wcscpy(name,tools[k].event); name[0]=(wchar_t)towupper(name[0]);
        if(k!=8) nav_add(EV_MAIN,0,name,a->event[0]=='-'?L"":a->event);
        for(size_t i=0;i<_countof(controlRows);i++) if(controlRows[i].kind==EVENTROW && applies(controlRows+i,k))
            nav_add(EV_CONTROL,(int)controlRows[i].at,event_label(controlRows+i),(PCWSTR)((const char *)a+controlRows[i].at));
    }
}
static int object_of(PCWSTR fn) {
    if(!*fn || view!=1 || hostFile>=0 || plain()) return NAV_GENERAL;
    for(int pass=-1;pass<doc.count+1;pass++) {
        int object=pass==doc.count?NAV_MENU:pass;
        events_of(object);
        for(int i=0;i<navCount;i++) if(!wcscmp(navRows[i].fn,fn)) return object;
    }
    return NAV_GENERAL;
}
static unsigned add_sum(unsigned h,PCWSTR s) { for(;*s;s++) h=(h^*s)*16777619u; return (h^1)*16777619u; }
static void refresh_navigation(void) {
    if(!view || !navObject) return;
    int at=caret(),row=row_of(shown_code(),at);
    if(row!=navLine) { navLine=row; damage_gutter(); }
    if(!scan_functions(6)) { SetTimer(frame,62,15,NULL); return; }
    if(!options.lists || SendMessageW(navObject,CB_GETDROPPEDSTATE,0,0) || SendMessageW(navEvent,CB_GETDROPPEDSTATE,0,0)) return;
    int inside=navInside=function_at(at),forms_here=view==1 && hostFile<0 && !plain(); wchar_t fn[64]=L"";
    if(inside>=0) function_name(inside,fn);
    if(navPinned && (wcscmp(fn,navPin) || navChosen>=doc.count || !forms_here)) navPinned=0;
    if(!navPinned) navChosen=object_of(fn);
    unsigned sum=add_sum(2166136261u,forms_here?*doc.menu?L"m":L"f":L"g");
    if(forms_here) for(int i=0;i<doc.count;i++) sum=add_sum(sum,doc.controls[i].name);
    if(sum!=objectSum) {
        objectSum=sum; SendMessageW(navObject,CB_RESETCONTENT,0,0);
        for(int i=NAV_GENERAL;i<(forms_here?doc.count:-1);i++)
            SendMessageW(navObject,CB_SETITEMDATA,(WPARAM)SendMessageW(navObject,CB_ADDSTRING,0,(LPARAM)(i==NAV_GENERAL?L"(General)":i==NAV_FORM?L"Form":doc.controls[i].name)),i);
        if(forms_here && *doc.menu) SendMessageW(navObject,CB_SETITEMDATA,(WPARAM)SendMessageW(navObject,CB_ADDSTRING,0,(LPARAM)L"(Menu)"),NAV_MENU);
    }
    for(int i=0;i<(int)SendMessageW(navObject,CB_GETCOUNT,0,0);i++) if((int)SendMessageW(navObject,CB_GETITEMDATA,(WPARAM)i,0)==navChosen && SendMessageW(navObject,CB_GETCURSEL,0,0)!=i) SendMessageW(navObject,CB_SETCURSEL,(WPARAM)i,0);
    events_of(navChosen);
    sum=2166136261u; for(int i=0;i<navCount;i++) sum=add_sum(add_sum(sum,navRows[i].label),navRows[i].fn);
    if(sum!=eventSum) {
        eventSum=sum; SendMessageW(navEvent,CB_RESETCONTENT,0,0);
        for(int i=0;i<navCount;i++) SendMessageW(navEvent,CB_ADDSTRING,0,(LPARAM)navRows[i].label);
    }
    int pick=-1;
    for(int i=0;i<navCount && pick<0;i++) if(*fn?navRows[i].type==EV_FUNCTION?navRows[i].at==inside:!wcscmp(navRows[i].fn,fn):navRows[i].type==EV_TOP) pick=i;
    if(SendMessageW(navEvent,CB_GETCURSEL,0,0)!=pick) SendMessageW(navEvent,CB_SETCURSEL,(WPARAM)pick,0);
}
static void jump_to(int pos) {
    SendMessageW(app->source,EM_SETSEL,pos,pos); SendMessageW(app->source,EM_SCROLLCARET,0,0); SetFocus(app->source);
}
/* Give an event its function, then show it. */
static void choose_event(int i) {
    wchar_t fn[100]; EventRow e=navRows[i];
    if(e.type==EV_TOP) { jump_to(0); return; }
    wcscpy(fn,e.fn);
    if(!*fn) {
        PCWSTR owner=navChosen>=0?doc.controls[navChosen].name:L"form";
        PCWSTR word=e.type==EV_MAIN?tools[type_of(doc.controls[navChosen].kind)].event:e.type==EV_CONTROL && e.at==(int)offsetof(Widget,twice)?L"double":e.type==EV_CONTROL && e.at==(int)offsetof(Widget,right)?L"right":e.label;
        swprintf_s(fn,100,L"%s_%s",owner,word); _wcslwr_s(fn,100);
        if(wcslen(fn)>63) { note(L"Shorten the control name first"); return; }
        remember();
        if(e.type==EV_MAIN) wcscpy(doc.controls[navChosen].event,fn);
        else wcscpy((wchar_t *)(void *)((e.type==EV_FORM?(char *)&doc:(char *)(doc.controls+navChosen))+e.at),fn);
        changed();
    }
    if(e.type==EV_FUNCTION) { wchar_t now[64]; if(e.at<functionCount && !wcscmp(function_name(e.at,now),fn)) { int open=functions[e.at].open+1; while(iswspace(letter(open))) open++; jump_to(open); } return; }
    capture_source(); navPinned=0; show_handler(fn); refresh_navigation();
}
static void choose_navigation(int which) {
    int i=(int)SendMessageW(which?navEvent:navObject,CB_GETCURSEL,0,0);
    if(i<0) return;
    if(which) { if(i<navCount) choose_event(i); return; }
    navChosen=(int)SendMessageW(navObject,CB_GETITEMDATA,(WPARAM)i,0);
    int inside=function_at(caret()); *navPin=0;
    if(inside>=0) function_name(inside,navPin);
    events_of(navChosen);
    if(navChosen==NAV_GENERAL) { jump_to(0); return; }
    /* An object with code opens at its first event. Otherwise wait for a choice. */
    for(int j=0;j<navCount;j++) if(*navRows[j].fn && function_named(navRows[j].fn)>=0) { choose_event(j); return; }
    navPinned=1; refresh_navigation(); SetFocus(navEvent);
    note(L"Choose an event on the right to write its code");
}
static void draw_navigation(const DRAWITEMSTRUCT *d) {
    HDC dc=d->hDC; RECT r=d->rcItem; wchar_t s[80]=L""; int saved=SaveDC(dc),hot=d->itemState&ODS_SELECTED;
    SetDCBrushColor(dc,hot?RGB(26,104,213):back); FillRect(dc,&r,GetStockObject(DC_BRUSH));
    if((int)d->itemID>=0) {
        int events=d->hwndItem==navEvent,i=(int)d->itemID,done=0;
        if(events && i<navCount) { wcscpy(s,navRows[i].label); done=*navRows[i].fn && function_named(navRows[i].fn)>=0; }
        else if(!events) SendMessageW(d->hwndItem,CB_GETLBTEXT,(WPARAM)i,(LPARAM)s);
        SetBkMode(dc,TRANSPARENT); r.left+=dip(8); r.right-=dip(8);
        SetTextColor(dc,hot?RGB(255,255,255):ink); SelectObject(dc,done && navRows[i].type!=EV_FUNCTION?bold:ui);
        DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
        int object=events?0:(int)SendMessageW(d->hwndItem,CB_GETITEMDATA,(WPARAM)i,0);
        PCWSTR more=events?(i<navCount && navRows[i].type>EV_FUNCTION?navRows[i].fn:L""):object>=0 && object<doc.count?doc.controls[object].kind:L"";
        SetTextColor(dc,hot?RGB(225,235,250):muted); SelectObject(dc,ui);
        DrawTextW(dc,more,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_RIGHT);
    }
    RestoreDC(dc,saved);
}
static void create_navigation(void) {
    for(int i=0;i<2;i++) {
        HWND w=CreateWindowExW(0,L"COMBOBOX",i?L"Event":L"Object",WS_CHILD|WS_VSCROLL|WS_TABSTOP|CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS,0,0,100,400,canvas,(HMENU)(INT_PTR)(570+i),GetModuleHandleW(NULL),NULL);
        if(i) navEvent=w; else navObject=w;
    }
    SendMessageW(navEvent,CB_SETCUEBANNER,0,(LPARAM)L"Choose an event");
}
enum { BADGE_WIDTH=190 };
static void arrange_navigation(void) {
    int seen=nav_height()>0,room=cw-(cw>620?BADGE_WIDTH:0)-18,w=max(60,room/2);
    for(int i=0;i<2;i++) {
        HWND c=i?navEvent:navObject;
        if(!seen) { ShowWindow(c,SW_HIDE); continue; }
        SendMessageW(c,CB_SETITEMHEIGHT,(WPARAM)-1,dip(20)); SendMessageW(c,CB_SETITEMHEIGHT,0,dip(24));
        SetWindowPos(c,NULL,dip(6+i*(w+6)),dip(TAB_HEIGHT+5),dip(w),dip(430),SWP_NOZORDER|SWP_NOACTIVATE);
        SendMessageW(c,CB_SETDROPPEDWIDTH,(WPARAM)dip(max(w,340)),0);
        ShowWindow(c,SW_SHOWNA);
    }
}
static int in_badge(int x,int y) { return nav_height() && cw>620 && x>cw-BADGE_WIDTH && y>TAB_HEIGHT && y<TAB_HEIGHT+2+nav_height(); }
static void paint_navigation(HDC dc) {
    if(!nav_height()) return;
    /* A shade between the code and the panels, so the strip ends where the code ends. */
    COLORREF strip=blue==ink?panel:blend(tile,back,45);
    box(dc,0,TAB_HEIGHT+1,cw,nav_height()+1,strip); box(dc,0,TAB_HEIGHT+1+nav_height(),cw,1,line);
    if(cw<=620) return;
    int errors,warnings; wchar_t s[80]; count_problems(&errors,&warnings);
    if(editor_text()>CHECKED_LIVE && problemView!=view) { label(dc,cw-BADGE_WIDTH+6,TAB_HEIGHT+2,BADGE_WIDTH-18,nav_height(),L"Large file, no live check",muted,1); return; }
    if(problemPage!=active || problemView!=view) return;
    if(!errors && !warnings) wcscpy(s,L"✓  No problems");
    else if(errors && warnings) swprintf_s(s,80,L"● %d  error%s    ▲ %d",errors,errors>1?L"s":L"",warnings);
    else swprintf_s(s,80,errors?L"●  %d error%s":L"▲  %d warning%s",errors+warnings,errors+warnings>1?L"s":L"");
    label(dc,cw-BADGE_WIDTH+6,TAB_HEIGHT+2,BADGE_WIDTH-18,nav_height(),s,errors?RGB(238,80,95):warnings?RGB(222,150,30):muted,1);
}
