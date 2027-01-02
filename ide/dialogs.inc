/* Dialogs for the settings that do not fit the property window. Their
   layouts are ordinary forms. Fields keep the numbers from roles.def. */
static void field_text(HWND w,int id,wchar_t *out,int n) {
    GetDlgItemTextW(w,id,out,n);
    size_t len=wcslen(out),skip=wcsspn(out,L" \t");
    while(len>skip && (out[len-1]==' ' || out[len-1]=='\t')) out[--len]=0;
    memmove(out,out+skip,(len-skip+1)*sizeof *out);
}
static wchar_t *handler_body(PCWSTR fn) {
    wchar_t *at=source[0];
    while((at=wcsstr(at,fn))) {
        wchar_t *p=at+wcslen(fn);
        if((at!=source[0] && (iswalnum(at[-1]) || at[-1]=='_')) || iswalnum(*p) || *p=='_') { at=p; continue; }
        p+=wcsspn(p,L" \t\r\n");
        if(*p=='(' && (p=wcschr(p,')'))) {
            p++; p+=wcsspn(p,L" \t\r\n");
            if(*p=='{') return p+1;
        }
        at+=wcslen(fn);
    }
    return NULL;
}
/* Return the position for the caret. Add an empty function when needed. */
static wchar_t *ensure_handler(PCWSTR fn) {
    wchar_t *body=handler_body(fn),stub[200];
    if(body) return body+wcsspn(body,L" \t\r\n");
    swprintf_s(stub,200,L"\r\nvoid %s(Main *form)\r\n{\r\n    (void)form;\r\n    \r\n}\r\n",fn);
    if(wcslen(source[0])+wcslen(stub)>=CAP) { note(L"Source buffer full"); return NULL; }
    wcscat(source[0],stub); dirty=1;
    return source[0]+wcslen(source[0])-5;
}
static int handler_field(HWND w,int id,wchar_t *out) {
    field_text(w,id,out,64);
    if(!*out || usable_id(out)) return 1;
    vc_message(w,L"Event handlers need a lowercase C name, for example name_leave. Leave the box empty for no handler.",L"Event handler",MB_OK);
    SetFocus(GetDlgItem(w,id)); return 0;
}
static int number_field(HWND w,int id,int low,int high,int *out) {
    wchar_t s[20]; field_text(w,id,s,20);
    int n=_wtoi(s);
    if(!*s) { *out=0; return 1; }
    if(wcslen(s)<7 && !s[wcsspn(s,L"0123456789")] && (!n || (n>=low && n<=high))) { *out=n; return 1; }
    wchar_t text[120]; swprintf_s(text,120,L"Enter a number from %d to %d, or leave the box empty.",low,high);
    vc_message(w,text,L"Control options",MB_OK); SetFocus(GetDlgItem(w,id)); return 0;
}
/* Colors are stored with one added. Zero follows the theme. */
static int color_field(HWND w,int id,int *out) {
    wchar_t s[20],extra; unsigned value; field_text(w,id,s,20);
    if(!*s) { *out=0; return 1; }
    if(wcslen(s)==7 && *s=='#' && !s[1+wcsspn(s+1,L"0123456789abcdefABCDEF")] && swscanf(s+1,L"%6x%lc",&value,&extra)==1) { *out=(int)value+1; return 1; }
    vc_message(w,L"Enter a color such as #D02030, or leave the box empty to follow the theme.",L"Control options",MB_OK);
    SetFocus(GetDlgItem(w,id)); return 0;
}
static INT_PTR CALLBACK control_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(106,wp,lp)) return TRUE;
    Widget *a=current();
    if(msg==WM_INITDIALOG) {
        int k=type_of(a->kind),editable=k==2 || k==7 || k==20;
        wchar_t s[80];
        if(picks()>1) swprintf_s(s,80,L"Options for %d controls",picks()); else swprintf_s(s,80,L"Options for %s",a->name);
        SetWindowTextW(w,s);
        CheckDlgButton(w,601,!(a->style&S_DISABLED)); CheckDlgButton(w,602,!(a->style&S_HIDDEN));
        CheckDlgButton(w,603,!!(a->style&S_READONLY)); CheckDlgButton(w,604,!!(a->style&S_BOLD));
        PCWSTR sides[]={L"Default",L"Left",L"Center",L"Right"};
        for(int i=0;i<4;i++) SendDlgItemMessageW(w,605,CB_ADDSTRING,0,(LPARAM)sides[i]);
        SendDlgItemMessageW(w,605,CB_SETCURSEL,a->align,0);
        EnableWindow(GetDlgItem(w,603),editable); EnableWindow(GetDlgItem(w,605),k==1 || k==2);
        if(a->font) SetDlgItemInt(w,606,a->font,FALSE);
        if(a->color) { swprintf_s(s,80,L"#%06X",a->color-1); SetDlgItemTextW(w,607,s); }
        if(a->tab) SetDlgItemInt(w,609,a->tab,FALSE);
        SetDlgItemTextW(w,610,a->focus); SetDlgItemTextW(w,611,a->leave); SetDlgItemTextW(w,612,a->twice);
        int focusable=k!=1 && !(k>=8 && k<=13) && k!=17 && k!=18 && k!=21;
        EnableWindow(GetDlgItem(w,610),focusable); EnableWindow(GetDlgItem(w,611),focusable);
        EnableWindow(GetDlgItem(w,612),k<=1 || k==3 || k==4 || k==6 || k==9 || k==10 || k==15 || k==16 || k==17 || k==18 || k==19);
        for(int i=609;i<613;i++) if(picks()>1) EnableWindow(GetDlgItem(w,i),FALSE);
        for(int i=610;i<613;i++) SendDlgItemMessageW(w,i,EM_SETLIMITTEXT,63,0);
        dress(w,L"Control Options",L"How the selected control looks, and which functions run for its events."); return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==608) {
        static COLORREF custom[16]; int value=0;
        if(!color_field(w,607,&value)) return TRUE;
        value=max(0,value-1);
        CHOOSECOLORW pick={sizeof pick}; pick.hwndOwner=w; pick.lpCustColors=custom; pick.Flags=CC_RGBINIT|CC_FULLOPEN;
        pick.rgbResult=RGB(value>>16&255,value>>8&255,value&255);
        if(ChooseColorW(&pick)) {
            wchar_t s[20]; swprintf_s(s,20,L"#%02X%02X%02X",GetRValue(pick.rgbResult),GetGValue(pick.rgbResult),GetBValue(pick.rgbResult));
            SetDlgItemTextW(w,607,s);
        }
        return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDOK) {
        Widget next=*a;
        if(!number_field(w,606,6,200,&next.font) || !color_field(w,607,&next.color) || !number_field(w,609,1,9999,&next.tab) ||
           !handler_field(w,610,next.focus) || !handler_field(w,611,next.leave) || !handler_field(w,612,next.twice)) return TRUE;
        next.style=(IsDlgButtonChecked(w,601)?0:S_DISABLED)|(IsDlgButtonChecked(w,602)?0:S_HIDDEN)|
            (IsDlgButtonChecked(w,603)?S_READONLY:0)|(IsDlgButtonChecked(w,604)?S_BOLD:0)|(a->style&~15);
        next.align=clamp((int)SendDlgItemMessageW(w,605,CB_GETCURSEL,0,0),0,3);
        if(memcmp(&next,a,sizeof next)) {
            remember();
            for(int i=0;i<doc.count;i++) if(picked(i)) {
                Widget *b=doc.controls+i;
                b->style=(b->style&~15)|(next.style&15); b->align=next.align; b->font=next.font; b->color=next.color;
            }
            a->tab=next.tab; wcscpy(a->focus,next.focus); wcscpy(a->leave,next.leave); wcscpy(a->twice,next.twice);
            PCWSTR names[]={a->focus,a->leave,a->twice};
            for(int i=0;i<3;i++) if(*names[i]) ensure_handler(names[i]);
            changed();
        }
        EndDialog(w,IDOK); return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
    return dialog_colors(msg,wp);
}
static INT_PTR CALLBACK form_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(107,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) {
        CheckDlgButton(w,621,doc.fixed);
        PCWSTR names[]={doc.load,doc.close,doc.resize,doc.key};
        for(int i=0;i<4;i++) { SetDlgItemTextW(w,622+i,names[i]); SendDlgItemMessageW(w,622+i,EM_SETLIMITTEXT,63,0); }
        dress(w,L"Form Options",L"How the window behaves, and which functions run for its events."); return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDOK) {
        wchar_t next[4][64]; wchar_t *now[]={doc.load,doc.close,doc.resize,doc.key};
        int fixed=IsDlgButtonChecked(w,621)==BST_CHECKED,differs=fixed!=doc.fixed;
        for(int i=0;i<4;i++) { if(!handler_field(w,622+i,next[i])) return TRUE; differs|=wcscmp(next[i],now[i]); }
        if(differs) {
            remember(); doc.fixed=fixed;
            for(int i=0;i<4;i++) { wcscpy(now[i],next[i]); if(*next[i]) ensure_handler(next[i]); }
            changed();
        }
        EndDialog(w,IDOK); return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
    return dialog_colors(msg,wp);
}
/* Returns the first bad line, or zero. An accepted menu is ready to save. */
static int check_menu(wchar_t *text,wchar_t *out) {
    int row=0,any=0;
    *out=0;
    for(wchar_t *p=text;*p;) {
        size_t n=wcscspn(p,L"\r\n");
        wchar_t *next=p+n; row++;
        if(*next=='\r') *next++=0;
        if(*next=='\n') *next++=0;
        if(p[wcsspn(p,L" \t")]) {
            MenuLine item;
            if(!check_menu_line(p,&item) || (!any && item.level) || wcslen(out)+wcslen(p)+3>MENU_TEXT) return row;
            wchar_t fn[64]; swprintf_s(fn,64,L"%hs",item.handler);
            if(*fn && !usable_id(fn)) return row;
            any=1; wcscat(out,p); wcscat(out,L"\r\n");
        }
        p=next;
    }
    return 0;
}
static void menu_handlers(PCWSTR text) {
    wchar_t row[300];
    while(*text) {
        size_t n=wcscspn(text,L"\r\n"); MenuLine item;
        wcsncpy_s(row,300,text,min(n,299));
        if(n && check_menu_line(row,&item) && *item.handler) {
            wchar_t fn[64]; swprintf_s(fn,64,L"%hs",item.handler); ensure_handler(fn);
        }
        text+=n; text+=wcsspn(text,L"\r\n");
    }
}
static INT_PTR CALLBACK menus_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(108,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) {
        SendDlgItemMessageW(w,631,EM_SETLIMITTEXT,MENU_TEXT-64,0);
        SetDlgItemTextW(w,631,*doc.menu?doc.menu:L"&File\r\n  &Open… [Ctrl+O] > open_click\r\n  -\r\n  E&xit > exit_click\r\n");
        dress(w,L"Application Menu",L"Type the menus of your program. Indented lines become the items."); return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDOK) {
        static wchar_t text[MENU_TEXT],next[MENU_TEXT];
        GetDlgItemTextW(w,631,text,MENU_TEXT);
        int bad=check_menu(text,next);
        if(bad) {
            wchar_t message[220];
            swprintf_s(message,220,L"Check line %d. Start with a menu name. Indent its items, for example \"  &Open [Ctrl+O] > open_click\". Shortcuts need Ctrl, Alt or a function key.",bad);
            vc_message(w,message,L"Menu",MB_OK); SetFocus(GetDlgItem(w,631)); return TRUE;
        }
        if(wcscmp(next,doc.menu)) { remember(); wcscpy(doc.menu,next); menu_handlers(next); changed(); }
        EndDialog(w,IDOK); return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
    return dialog_colors(msg,wp);
}
static INT_PTR CALLBACK goto_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(109,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) { SendDlgItemMessageW(w,641,EM_SETLIMITTEXT,6,0); SetDlgItemInt(w,641,breakpoint_row(),FALSE); SendDlgItemMessageW(w,641,EM_SETSEL,0,-1); dress(w,L"Go to Line",L"Jump to a line of the source on screen."); return TRUE; }
    if(msg==WM_COMMAND && LOWORD(wp)==IDOK) { int row=(int)GetDlgItemInt(w,641,NULL,FALSE); EndDialog(w,row); return TRUE; }
    if(msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) { EndDialog(w,0); return TRUE; }
    return dialog_colors(msg,wp);
}
static INT_PTR CALLBACK file_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND && dialog_notify(110,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) { SendDlgItemMessageW(w,651,EM_SETLIMITTEXT,60,0); dress(w,L"Add Source File",L"Use extra .c and .h files for code that several forms share."); return TRUE; }
    if(msg==WM_COMMAND && LOWORD(wp)==IDOK) {
        wchar_t name[64]; field_text(w,651,name,64);
        if(!valid_extra(name)) { vc_message(w,L"Use letters, digits, underscores or hyphens and end with .c or .h.",L"Source file",MB_OK); return TRUE; }
        EndDialog(w,IDOK); add_extra(name); return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
    return dialog_colors(msg,wp);
}
static INT_PTR show_dialog(int id,DLGPROC proc) {
    /* The dialogs may append handlers, so start from the text on screen. */
    capture_source();
    INT_PTR result=DialogBoxW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(id),frame,proc);
    if(view) { sync_editor(view-1); needScan=1; highlight(); }
    return result;
}
/* File → New Project. */
static INT_PTR CALLBACK new_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    static int shown; static HFONT large;
    if(msg==WM_COMMAND && dialog_notify(113,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) {
        shown=-1;
        for(int i=0;i<KINDS;i++) SendDlgItemMessageW(w,701,LB_ADDSTRING,0,(LPARAM)projectKinds[i].caption);
        SendDlgItemMessageW(w,701,LB_SETITEMHEIGHT,0,dress_dip(w,34)); SendDlgItemMessageW(w,701,LB_SETCURSEL,0,0);
        SendDlgItemMessageW(w,704,EM_SETLIMITTEXT,48,0);
        dress(w,L"New Project",L"Choose what you want to make. Each type starts with a small example that runs.");
        large=dress_font(w,18,600); SendDlgItemMessageW(w,702,WM_SETFONT,(WPARAM)large,TRUE); RemovePropW(GetDlgItem(w,702),L"VCQuiet"); RemovePropW(GetDlgItem(w,703),L"VCQuiet");
        SendMessageW(w,WM_COMMAND,MAKEWPARAM(701,LBN_SELCHANGE),0);
        SetFocus(GetDlgItem(w,701)); return FALSE;
    }
    if(msg==WM_DESTROY) { DeleteObject(large); return FALSE; }
    if(msg==WM_COMMAND) {
        int id=LOWORD(wp),code=HIWORD(wp),kind=(int)SendDlgItemMessageW(w,701,LB_GETCURSEL,0,0); wchar_t name[49];
        if(id==701 && code==LBN_SELCHANGE && kind>=0) {
            /* A name that was typed stays. A suggested one follows the type. */
            GetDlgItemTextW(w,704,name,49);
            if(shown<0 || !wcscmp(name,projectKinds[shown].start)) SetDlgItemTextW(w,704,projectKinds[kind].start);
            shown=kind; SetDlgItemTextW(w,702,projectKinds[kind].caption); SetDlgItemTextW(w,703,projectKinds[kind].about); return TRUE;
        }
        if((id==IDOK || (id==701 && code==LBN_DBLCLK)) && kind>=0) {
            GetDlgItemTextW(w,704,name,49);
            if(!valid_export(name)) {
                vc_message(w,L"Use letters from A to Z, digits, underscores and hyphens for the name. Windows reserves a few names such as CON.",L"Project name",MB_ICONWARNING);
                SetFocus(GetDlgItem(w,704)); return TRUE;
            }
            EndDialog(w,IDOK);
            if(new_project(kind,name)) { wchar_t text[200]; swprintf_s(text,200,L"%s    •    F5 %s    •    Ctrl+S saves the project",projectKinds[kind].caption,runnable(kind)?L"builds and starts it":L"builds it"); note(text); }
            return TRUE;
        }
        if(id==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
    }
    return dialog_colors(msg,wp);
}
/* A themed menu built at run time. NULL names are separators. */
static int choose(PCWSTR *names,int count,int icon,HWND w,int x,int y) {
    HMENU menu=CreatePopupMenu();
    Action *items=calloc((size_t)count+1,sizeof *items);
    if(!items) { DestroyMenu(menu); return 0; }
    HBRUSH brush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush}; SetMenuInfo(menu,&info);
    for(int i=0;i<count;i++) {
        items[i]=(Action){icon,names[i],NULL,420,0};
        if(names[i]) AppendMenuW(menu,MF_OWNERDRAW,i+1,(PCWSTR)&items[i]);
        else AppendMenuW(menu,MF_SEPARATOR|MF_OWNERDRAW,0,NULL);
    }
    POINT p={dip(x),dip(y)}; ClientToScreen(w,&p);
    int pick=track_menu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y);
    DestroyMenu(menu); DeleteObject(brush); free(items);
    return pick;
}
static void files_menu(void) {
    PCWSTR names[260]; wchar_t remove[100]; int n=0;
    for(int i=0;i<extraCount;i++) names[n++]=extras[i].name;
    if(extraCount) names[n++]=NULL;
    names[n++]=L"Add source file…";
    int removable=view==3 && extraActive>=0;
    if(removable) { swprintf_s(remove,100,L"Remove %s from project",extras[extraActive].name); names[n++]=remove; }
    int pick=choose(names,n,CODE,canvas,filesX,TAB_HEIGHT);
    if(!pick) return;
    if(pick<=extraCount) open_extra(pick-1);
    else if(pick==n-removable) show_dialog(110,file_dialog);
    else if(removable && pick==n) remove_extra(extraActive);
}
static void recent_menu(void) {
    static wchar_t list[RECENTS][MAX_PATH]; PCWSTR names[RECENTS];
    int n=recent_list(list);
    if(!n) { note(L"Recent projects appear here after you open or save one."); return; }
    for(int i=0;i<n;i++) names[i]=list[i];
    int pick=choose(names,n,OPEN,header,38,30);
    if(!pick || !can_close(app)) return;
    if(GetFileAttributesW(list[pick-1])==INVALID_FILE_ATTRIBUTES) { note(L"This project was moved or deleted."); return; }
    wchar_t file[MAX_PATH]; wcscpy(file,list[pick-1]);
    load_project(file);
    if(!_wcsicmp(path,file)) recent_project(file);
}
/* Alignment follows the lead control. Spacing keeps the outer two fixed. */
static const int *orderAxis;
static int compare_place(const void *a,const void *b) {
    const Widget *p=doc.controls+*(const int *)a,*q=doc.controls+*(const int *)b;
    int d=orderAxis?p->y-q->y:p->x-q->x;
    return d?d:*(const int *)a-*(const int *)b;
}
static void align_items(int id) {
    Widget *lead=current();
    remember();
    if(id==SPREADX || id==SPREADY) {
        static const int vertical=1;
        int *list=malloc(doc.count*sizeof *list),n=0,used=0;
        if(!list) return;
        for(int i=0;i<doc.count;i++) if(picked(i)) list[n++]=i;
        orderAxis=id==SPREADY?&vertical:NULL;
        qsort(list,n,sizeof *list,compare_place);
        Widget *a=doc.controls+list[0],*b=doc.controls+list[n-1];
        int start=orderAxis?a->y+a->h:a->x+a->w,end=orderAxis?b->y:b->x;
        for(int i=1;i<n-1;i++) used+=orderAxis?doc.controls[list[i]].h:doc.controls[list[i]].w;
        int gap=end-start-used,done=0;
        for(int i=1;i<n-1;i++) {
            Widget *c=doc.controls+list[i];
            int at=start+done+MulDiv(gap,i,n-1);
            if(orderAxis) { c->y=clamp(at,0,doc.height-c->h); done+=c->h; }
            else { c->x=clamp(at,0,doc.width-c->w); done+=c->w; }
        }
        free(list); changed(); return;
    }
    for(int i=0;i<doc.count;i++) if(picked(i) && i!=doc.sel) {
        Widget *a=doc.controls+i;
        if(id==ALIGNLEFT) a->x=min(lead->x,doc.width-a->w);
        if(id==ALIGNRIGHT) a->x=max(0,lead->x+lead->w-a->w);
        if(id==ALIGNTOP) a->y=min(lead->y,doc.height-a->h);
        if(id==ALIGNBOTTOM) a->y=max(0,lead->y+lead->h-a->h);
        if(id==SAMEWIDTH) a->w=min(lead->w,doc.width-a->x);
        if(id==SAMEHEIGHT) a->h=min(lead->h,doc.height-a->y);
    }
    changed();
}
/* Move the whole selection. Its members keep their relative positions. */
static void center_items(int horizontal) {
    int l=INT_MAX,t=INT_MAX,r=0,b=0;
    for(int i=0;i<doc.count;i++) if(picked(i)) {
        const Widget *a=doc.controls+i;
        l=min(l,a->x); t=min(t,a->y); r=max(r,a->x+a->w); b=max(b,a->y+a->h);
    }
    remember();
    for(int i=0;i<doc.count;i++) if(picked(i)) {
        if(horizontal) doc.controls[i].x+=(doc.width-r+l)/2-l;
        else doc.controls[i].y+=(doc.height-b+t)/2-t;
    }
    changed();
}
static void restack_items(int front) {
    Widget *next=malloc(doc.count*sizeof *next);
    if(!next) return;
    remember();
    int n=0,sel=doc.sel;
    for(int pass=0;pass<2;pass++) for(int i=0;i<doc.count;i++) if(picked(i)==(front?pass:!pass)) {
        if(i==doc.sel) sel=n;
        next[n++]=doc.controls[i];
    }
    memcpy(doc.controls,next,doc.count*sizeof *next); doc.sel=sel;
    free(next); changed();
}
/* The clipboard holds copies, so it outlives forms and projects. */
static void copy_items(void) {
    Widget *list=malloc(doc.count*sizeof *list);
    if(!list) { note(L"Out of memory copying controls"); return; }
    int n=0;
    for(int i=0;i<doc.count;i++) if(picked(i) || goes_along(i)) list[n++]=doc.controls[i];
    free(copied); copied=list; copiedCount=n;
}
static void paste_items(const Widget *list,int count) {
    int from=doc.count;
    remember(); batch++;
    for(int i=0;i<count;i++) add(type_of(list[i].kind),list[i].x+16,list[i].y+16,list+i);
    /* Copies of controls on a tab control move onto its copy. */
    if(doc.count==from+count) for(int i=0;i<count;i++) for(int j=0;j<count;j++) if(j!=i && *list[i].holder && !wcscmp(list[i].holder,list[j].name)) {
        wcscpy(doc.controls[from+i].holder,doc.controls[from+j].name); doc.controls[from+i].page=list[i].page;
    }
    batch--;
    if(doc.count==from) { if(nu) discard(undo[--nu]); return; }
    for(int i=0;i<doc.count;i++) doc.controls[i].picked=i>=from;
    changed();
}
static void duplicate_items(void) {
    Widget *list=malloc(doc.count*sizeof *list); int n=0;
    if(!list) return;
    for(int i=0;i<doc.count;i++) if(picked(i) || goes_along(i)) list[n++]=doc.controls[i];
    paste_items(list,n); free(list);
}
