/* Toolbars with buttons of your own choice. A list of command numbers
   replaces the buttons of the form file. Nobody has to rebuild VisualC. */
static Action bar_item(int bar,int id) {
    if(id<0) return (Action){-1,L"",L"",12,0};
    for(const Action *a=extraBar[bar]->actions;a->id;a++) if(a->id==id) return *a;
    Action made={id,L"",L"",34,30}; const Action *known=lookup(id);
    if(known) { made.name=known->name; made.key=known->key; }
    if(known && generic_icon(id)) {
        /* Commands without a picture of their own show their name. */
        HDC dc=GetDC(frame); HGDIOBJ old=SelectObject(dc,ui); SIZE size={0};
        GetTextExtentPoint32W(dc,known->name,(int)wcslen(known->name),&size); SelectObject(dc,old); ReleaseDC(frame,dc);
        made.w=clamp(logical(size.cx)+46,60,240);
    }
    return made;
}
static int bar_list(int bar,int *ids) {
    int n=0; for(const Action *a=bar_actions(bar);a->id && n<BAR_ROOM;a++) ids[n++]=a->id;
    return n;
}
/* No list brings back the buttons the toolbar came with. */
static void set_bar(int bar,const int *ids,int n) {
    Action *next=NULL;
    if(ids) {
        next=calloc((size_t)n+1,sizeof *next); if(!next) return;
        for(int i=0;i<n;i++) next[i]=bar_item(bar,ids[i]);
    }
    free(ownBar[bar]); ownBar[bar]=next; barHot=-1;
}
static int bar_key(int bar) { return extraBar[bar]->role>=0?-1-extraBar[bar]->role:extraBar[bar]->identity; }
static void save_bars(FILE *f) {
    for(int i=0;i<customBarCount;i++) if(ownBar[i]) {
        fprintf(f,"bar %d",bar_key(i));
        for(const Action *a=ownBar[i];a->id;a++) {
            PCWSTR key=NULL; for(size_t j=0;j<_countof(catalog);j++) if(catalog[j].action.id==a->id) key=catalog[j].key;
            if(a->id<0) fputs(" -",f); else if(key) fprintf(f," %ls",key);
        }
        fputs("\n",f);
    }
}
static void read_bar(int which,char *words) {
    int ids[BAR_ROOM],n=0;
    for(int i=0;i<customBarCount;i++) if(bar_key(i)==which) {
        for(char *ctx=NULL,*p=words?strtok_s(words," \r\n",&ctx):NULL;p && n<BAR_ROOM;p=strtok_s(NULL," \r\n",&ctx)) {
            wchar_t key[64]; if(!strcmp(p,"-")) { ids[n++]=-1; continue; }
            swprintf_s(key,64,L"%.60hs",p);
            for(size_t j=0;j<_countof(catalog);j++) if(!wcscmp(catalog[j].key,key)) ids[n++]=catalog[j].action.id;
        }
        set_bar(i,ids,n); return;
    }
}
/* The dialog works on copies. Cancel leaves the toolbars alone. */
static struct { int ids[BAR_ROOM],n,own; } *barDraft;
static int barPick;
static int bar_offers(int id) { return !(id>=INSERT0 && id<INSERT0+NT) && !(id>=NEWPANE && id<=NEWCOMMAND); }
static PCWSTR bar_name(int id) { const Action *a=lookup(id); return id<0?L"──────  Separator":a?a->name:L""; }
static void fill_commands(HWND w) {
    wchar_t find[60],name[140]; HWND list=GetDlgItem(w,902); GetDlgItemTextW(w,901,find,60); _wcslwr_s(find,60);
    SendMessageW(list,WM_SETREDRAW,FALSE,0); SendMessageW(list,LB_RESETCONTENT,0,0);
    for(size_t i=0;i<_countof(catalog);i++) if(bar_offers(catalog[i].action.id)) {
        wcscpy_s(name,140,catalog[i].action.name); _wcslwr_s(name,140);
        if(*find && !wcsstr(name,find)) continue;
        LRESULT at=SendMessageW(list,LB_ADDSTRING,0,(LPARAM)catalog[i].action.name); SendMessageW(list,LB_SETITEMDATA,(WPARAM)at,catalog[i].action.id);
    }
    SendMessageW(list,LB_SETCURSEL,0,0); SendMessageW(list,WM_SETREDRAW,TRUE,0); InvalidateRect(list,NULL,TRUE);
}
static void fill_bar(HWND w,int select) {
    HWND list=GetDlgItem(w,903); SendMessageW(list,WM_SETREDRAW,FALSE,0); SendMessageW(list,LB_RESETCONTENT,0,0);
    for(int i=0;i<barDraft[barPick].n;i++) { int id=barDraft[barPick].ids[i]; LRESULT at=SendMessageW(list,LB_ADDSTRING,0,(LPARAM)bar_name(id)); SendMessageW(list,LB_SETITEMDATA,(WPARAM)at,id); }
    SendMessageW(list,LB_SETCURSEL,(WPARAM)clamp(select,-1,barDraft[barPick].n-1),0); SendMessageW(list,WM_SETREDRAW,TRUE,0); InvalidateRect(list,NULL,TRUE);
}
static void bar_insert(HWND w,int id) {
    int at=(int)SendDlgItemMessageW(w,903,LB_GETCURSEL,0,0)+1,*n=&barDraft[barPick].n,*ids=barDraft[barPick].ids;
    if(*n>=BAR_ROOM || !id) return;
    if(id>0) for(int i=0;i<*n;i++) if(ids[i]==id) { SendDlgItemMessageW(w,903,LB_SETCURSEL,i,0); return; } /* Once is enough. */
    memmove(ids+at+1,ids+at,(size_t)(*n-at)*sizeof *ids); ids[at]=id; ++*n; barDraft[barPick].own=1; fill_bar(w,at);
}
static void bar_remove(HWND w) {
    int at=(int)SendDlgItemMessageW(w,903,LB_GETCURSEL,0,0),*n=&barDraft[barPick].n,*ids=barDraft[barPick].ids;
    if(at<0 || at>=*n) return;
    memmove(ids+at,ids+at+1,(size_t)(*n-at-1)*sizeof *ids); --*n; barDraft[barPick].own=1; fill_bar(w,at);
}
static void bar_shift(HWND w,int by) {
    int at=(int)SendDlgItemMessageW(w,903,LB_GETCURSEL,0,0),to=at+by,*ids=barDraft[barPick].ids;
    if(at<0 || to<0 || to>=barDraft[barPick].n) return;
    int id=ids[at]; ids[at]=ids[to]; ids[to]=id; barDraft[barPick].own=1; fill_bar(w,to);
}
static void draw_command(const DRAWITEMSTRUCT *d) {
    wchar_t text[140]=L""; HDC dc=d->hDC; int saved=SaveDC(dc),on=(d->itemState&ODS_SELECTED)!=0,id=(int)d->itemData; RECT r=d->rcItem;
    SetDCBrushColor(dc,on?blue==ink?GetSysColor(COLOR_HIGHLIGHT):tile:back); FillRect(dc,&r,GetStockObject(DC_BRUSH));
    if((int)d->itemID>=0 && SendMessageW(d->hwndItem,LB_GETTEXTLEN,d->itemID,0)<140) {
        SendMessageW(d->hwndItem,LB_GETTEXT,d->itemID,(LPARAM)text);
        if(on) { RECT edge=r; edge.right=edge.left+dip(3); SetDCBrushColor(dc,blue); FillRect(dc,&edge,GetStockObject(DC_BRUSH)); }
        SetViewportOrgEx(dc,r.left,r.top,NULL); if(id>0) flat(dc,4,0,30,logical(r.bottom-r.top),id,1); SetViewportOrgEx(dc,0,0,NULL);
        r.left+=dip(40); SelectObject(dc,(HFONT)SendMessageW(d->hwndItem,WM_GETFONT,0,0)); SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,id<0?muted:on && blue==ink?GetSysColor(COLOR_HIGHLIGHTTEXT):ink); DrawTextW(dc,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    }
    RestoreDC(dc,saved);
}
/* Lists with pictures draw a thin frame like every other field. */
static LRESULT CALLBACK thin_frame(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data; if(msg==WM_NCDESTROY) RemoveWindowSubclass(c,thin_frame,id);
    LRESULT result=DefSubclassProc(c,msg,wp,lp);
    if(msg==WM_NCPAINT || msg==WM_SETFOCUS || msg==WM_KILLFOCUS) {
        RECT r; GetWindowRect(c,&r); OffsetRect(&r,-r.left,-r.top); HDC dc=GetWindowDC(c);
        SetDCBrushColor(dc,GetFocus()==c?blue:muted); FrameRect(dc,&r,GetStockObject(DC_BRUSH)); ReleaseDC(c,dc);
    }
    return result;
}
static void thin_list(HWND c) {
    SetWindowLongPtrW(c,GWL_EXSTYLE,GetWindowLongPtrW(c,GWL_EXSTYLE)&~WS_EX_CLIENTEDGE); SetWindowLongPtrW(c,GWL_STYLE,GetWindowLongPtrW(c,GWL_STYLE)|WS_BORDER);
    SetWindowSubclass(c,thin_frame,9,0); SetWindowPos(c,NULL,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);
}
static INT_PTR CALLBACK bars_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_DRAWITEM && (wp==902 || wp==903)) { draw_command((const DRAWITEMSTRUCT *)lp); return TRUE; }
    if(msg==WM_INITDIALOG) {
        barDraft=calloc((size_t)customBarCount,sizeof *barDraft); if(!barDraft) { EndDialog(w,IDCANCEL); return TRUE; }
        for(int i=0;i<customBarCount;i++) { barDraft[i].n=bar_list(i,barDraft[i].ids); barDraft[i].own=ownBar[i]!=NULL; SendDlgItemMessageW(w,900,CB_ADDSTRING,0,(LPARAM)extraBar[i]->box.text); }
        barPick=clamp(barPick,0,customBarCount-1); SendDlgItemMessageW(w,900,CB_SETCURSEL,barPick,0);
        SendDlgItemMessageW(w,901,EM_SETCUEBANNER,TRUE,(LPARAM)L"Find a command"); SendDlgItemMessageW(w,901,EM_SETLIMITTEXT,58,0);
        dress(w,L"Customize Toolbars",L"Choose the buttons and their order. Commands without a picture show their name.");
        for(int i=902;i<904;i++) { SendDlgItemMessageW(w,i,LB_SETITEMHEIGHT,0,dress_dip(w,28)); thin_list(GetDlgItem(w,i)); }
        fill_commands(w); fill_bar(w,0); SetFocus(GetDlgItem(w,901)); return FALSE;
    }
    if(msg==WM_DESTROY) { free(barDraft); barDraft=NULL; return FALSE; }
    if(msg!=WM_COMMAND || !barDraft) return dialog_colors(msg,wp);
    int id=LOWORD(wp),code=HIWORD(wp),offered=(int)SendDlgItemMessageW(w,902,LB_GETCURSEL,0,0);
    offered=offered<0?0:(int)SendDlgItemMessageW(w,902,LB_GETITEMDATA,offered,0);
    if(id==900 && code==CBN_SELCHANGE) { barPick=max(0,(int)SendDlgItemMessageW(w,900,CB_GETCURSEL,0,0)); fill_bar(w,0); }
    else if(id==901 && code==EN_CHANGE) fill_commands(w);
    else if(id==904 || (id==902 && code==LBN_DBLCLK)) bar_insert(w,offered);
    else if(id==905 || (id==903 && code==LBN_DBLCLK)) bar_remove(w);
    else if(id==906 || id==907) bar_shift(w,id==906?-1:1);
    else if(id==908) bar_insert(w,-1);
    else if(id==909) {
        int n=0; for(const Action *a=extraBar[barPick]->actions;a->id && n<BAR_ROOM;a++) barDraft[barPick].ids[n++]=a->id;
        barDraft[barPick].n=n; barDraft[barPick].own=0; fill_bar(w,0);
    } else if(id==IDOK) {
        for(int i=0;i<customBarCount;i++) set_bar(i,barDraft[i].own?barDraft[i].ids:NULL,barDraft[i].n);
        arrange(); InvalidateRect(header,NULL,FALSE); EndDialog(w,IDOK);
    } else if(id==IDCANCEL) EndDialog(w,IDCANCEL);
    return TRUE;
}
/* A menu for one place on the screen. Lines with a command take its name,
   key and state from the catalog. The others return their own number. */
typedef struct { int command,pick,icon; PCWSTR name; int off; } AreaLine;
#define AREA_COMMAND(id) {id,0,0,NULL,0}
#define AREA_LINE {0,0,0,NULL,0}
static int area_menu(const AreaLine *lines,int n,int x,int y) {
    Action items[32]; HMENU menu=CreatePopupMenu(); HBRUSH brush=CreateSolidBrush(panel); int some=0,rule=0;
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush}; SetMenuInfo(menu,&info);
    for(int i=0;i<n && i<32;i++) {
        const AreaLine *l=lines+i; if(!l->command && !l->pick) { rule=some; continue; }
        if(l->off<0) continue; /* Makes no sense here. */
        if(rule) { AppendMenuW(menu,MF_SEPARATOR|MF_OWNERDRAW,0,NULL); rule=0; }
        const Action *known=l->command?lookup(l->command):NULL; if(l->command && !known) continue;
        items[i]=known?*known:(Action){-l->icon,l->name,NULL,0,0}; items[i].w=items[i].h=0; if(l->name) items[i].name=l->name;
        AppendMenuW(menu,MF_OWNERDRAW|(known?enabled(l->command)?0:MF_GRAYED:l->off?MF_GRAYED:0),(UINT_PTR)i+1,(PCWSTR)&items[i]); some=1;
    }
    hide_tip();
    int at=track_menu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,x,y);
    DestroyMenu(menu); DeleteObject(brush); InvalidateRect(header,NULL,FALSE);
    if(!at) return 0;
    if(lines[at-1].command) { command(lines[at-1].command); return 0; }
    return lines[at-1].pick;
}
/* The menu for a toolbar names the button below the pointer. */
static void bar_menu(int x,int y) {
    int hit=custom_strip(NULL,x,y,NULL),bar=-1; wchar_t remove[180]=L"";
    for(int i=0;i<customBarCount;i++) if(stripTop[i]>=0 && y>=stripTop[i] && y<stripTop[i]+34 && x>=stripLeft[i] && x<stripRight[i]) bar=i;
    if(hit>0) swprintf_s(remove,180,L"Remove “%s”",bar_name(hit));
    AreaLine lines[]={AREA_COMMAND(TOOLBAR),AREA_COMMAND(FORMATBAR),AREA_LINE,
        {0,1,CUT,remove,hit>0 && bar>=0?0:-1},{0,2,UNDO,L"Restore the original buttons",bar>=0 && ownBar[bar]?0:-1},AREA_COMMAND(CUSTOMIZE)};
    POINT p={dip(x),dip(y)}; ClientToScreen(header,&p); if(bar>=0) barPick=bar;
    int pick=area_menu(lines,_countof(lines),p.x,p.y);
    if(pick==1) {
        int ids[BAR_ROOM],n=bar_list(bar,ids),out=0; for(int i=0;i<n;i++) if(ids[i]!=hit) ids[out++]=ids[i];
        set_bar(bar,ids,out);
    } else if(pick==2) set_bar(bar,NULL,0);
    if(pick) { arrange(); InvalidateRect(header,NULL,FALSE); }
}
