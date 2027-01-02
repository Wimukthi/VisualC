/* A right click offers what fits the place below the pointer. The designer
   and the code keep the menus from their form files. */
static void show_folder(PCWSTR file) {
    wchar_t text[MAX_PATH+20]; swprintf_s(text,MAX_PATH+20,L"/select,\"%s\"",file);
    ShellExecuteW(frame,L"open",L"explorer.exe",text,NULL,SW_SHOWNORMAL);
}
static void copy_words(PCWSTR s) {
    size_t n=(wcslen(s)+1)*sizeof *s; HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,n); if(!h) return;
    memcpy(GlobalLock(h),s,n); GlobalUnlock(h);
    if(OpenClipboard(frame)) { EmptyClipboard(); if(SetClipboardData(CF_UNICODETEXT,h)) h=NULL; CloseClipboard(); }
    if(h) GlobalFree(h);
}
/* The place on disk of one file of the project. Part 3 is a source file. */
static int disk_name(int page,int part,wchar_t *out) {
    if(hostFile>=0) return GetFullPathNameW(host_files[hostFile],MAX_PATH,out,NULL)>0;
    if(!*path) return 0;
    return part==3?extra_path(out,path,extras[page].name):file_for(out,path,page,part);
}
static void close_others(int keep) {
    Tab t=tabs[keep]; open_tab(&t); if(!tab_shown(&t)) return;
    for(int i=0;i<3;i++) if(t.view!=i) closedTabs|=1<<i;
    for(int i=0;i<extraCount;i++) if(t.view!=3 || t.extra!=i) extras[i].open=0;
    redraw();
}
static void tab_menu(int i,POINT p) {
    Tab t=tabs[i]; wchar_t file[MAX_PATH]; int saved=disk_name(t.view==3?t.extra:active,t.view,file),lone=tabCount<2;
    AreaLine lines[]={{0,1,DESIGN+(t.view?1:0)*(CODE-DESIGN),L"Show",tab_shown(&t)?-1:0},{0,2,REMOVE,L"Close",lone},{0,3,REMOVE,L"Close the others",lone || hostFile>=0},AREA_LINE,
        {0,4,COPY,L"Copy file name",0},{0,5,OPEN,L"Show in folder",!saved},AREA_LINE,{0,6,CUT,L"Remove from project",t.view==3?0:-1},AREA_COMMAND(SAVE)};
    switch(area_menu(lines,_countof(lines),p.x,p.y)) {
    case 1: open_tab(&t); break;
    case 2: close_tab(i); break;
    case 3: close_others(i); break;
    case 4: copy_words(saved?file:t.text); break;
    case 5: show_folder(file); break;
    case 6: remove_extra(t.extra); break;
    }
}
/* The line numbers act on the line that was clicked, not on the caret. */
static void gutter_menu(int y,POINT p) {
    POINT at={0,dip(y-uiEditor_document.y-nav_height())}; int n=(int)SendMessageW(app->source,EM_CHARFROMPOS,0,(LPARAM)&at); if(n<0) return;
    int ln=(int)SendMessageW(app->source,EM_EXLINEFROMCHAR,0,n),start=(int)SendMessageW(app->source,EM_LINEINDEX,ln,0);
    int r=fold_at(shown_code(),ln)>=0 || opens_block(shown_code(),ln)>=0;
    AreaLine lines[]={{0,1,MARK,L"Toggle Breakpoint",view!=1 || debugging()},{0,2,REMOVE,L"Remove all breakpoints",!nbreak || debugging()},AREA_LINE,
        {0,3,FOLD,L"Fold or open this block",!r},AREA_COMMAND(CONTRACT),AREA_COMMAND(EXPAND),AREA_LINE,{0,4,SELECTALL,L"Select this line",0},AREA_COMMAND(GOTOLINE)};
    switch(area_menu(lines,_countof(lines),p.x,p.y)) {
    case 1: SendMessageW(app->source,EM_SETSEL,n,n); SetFocus(app->source); toggle_breakpoint(); break;
    case 2: clear_breakpoints(); damage_gutter(); note(L"All breakpoints removed"); break;
    case 3: outline_action(0,start); break;
    case 4: SendMessageW(app->source,EM_SETSEL,start,SendMessageW(app->source,EM_LINEINDEX,ln+1,0)); SetFocus(app->source); break;
    }
}
static void strip_menu(POINT p) {
    AreaLine lines[]={AREA_COMMAND(NEXTERROR),AREA_COMMAND(FIXIT),AREA_COMMAND(CHECKC),AREA_LINE,AREA_COMMAND(OUTPUT),AREA_COMMAND(OPTIONS)};
    area_menu(lines,_countof(lines),p.x,p.y);
}
static void area_click(int x,int y) {
    POINT p={dip(x),dip(y)}; ClientToScreen(canvas,&p);
    if(closed) { AreaLine lines[]={AREA_COMMAND(NEW),AREA_COMMAND(OPEN),AREA_COMMAND(RECENT)}; area_menu(lines,_countof(lines),p.x,p.y); return; }
    arrange_tabs();
    if(y<TAB_HEIGHT) {
        int i=tab_at(x,y); if(i>=0) { tab_menu(i,p); return; }
        AreaLine lines[]={AREA_COMMAND(DESIGN),AREA_COMMAND(CODE),AREA_COMMAND(STATE),AREA_LINE,AREA_COMMAND(PROJFILES),AREA_COMMAND(ADDFORM)};
        area_menu(lines,_countof(lines),p.x,p.y); return;
    }
    if(!view) { popup(MENU_COUNT,p.x,p.y); return; }
    if(nav_height() && y<TAB_HEIGHT+2+nav_height()) strip_menu(p);
    else if(x<uiEditor_gutter.x+gutter_width()) gutter_menu(y,p);
    else popup(MENU_COUNT+1,p.x,p.y);
}
/* Lines of the log name places as Form1.c:12 or Form1.c(12). */
static int open_log_row(HWND w,int row) {
    wchar_t text[600]={599},name[80]; int n=(int)SendMessageW(w,EM_GETLINE,row,(LPARAM)text),best=INT_MAX,page=0,part=0,ln=0; text[clamp(n,0,599)]=0;
    for(int i=0;i<forms*2+extraCount;i++) {
        int extra=i>=forms*2; PCWSTR at;
        if(extra) wcscpy_s(name,80,extras[i-forms*2].name); else if(!plain() && i&1) swprintf_s(name,80,L"Form%d state.h",i/2+1); else page_file(name,80,settings.kind,i/2,1+(i&1));
        if((at=wcsstr(text,name))==NULL || (at>text && iswalnum(at[-1]))) continue;
        PCWSTR end=at+wcslen(name); if((*end!=':' && *end!='(') || !iswdigit(end[1]) || at-text>=best) continue;
        best=(int)(at-text); page=extra?i-forms*2:i/2; part=extra?3:1+(i&1); ln=_wtoi(end+1);
    }
    if(!ln) return 0;
    if(part==3) open_extra(page); else goto_page(page,part);
    goto_line(ln); return 1;
}
static void output_menu(int x,int y) {
    CHARRANGE sel; SendMessageW(output,EM_GETSEL,(WPARAM)&sel.cpMin,(LPARAM)&sel.cpMax);
    AreaLine lines[]={{0,1,COPY,L"Copy",sel.cpMin==sel.cpMax},{0,2,SELECTALL,L"Select All",0},{0,3,REMOVE,L"Clear the log",job!=NULL},{0,5,UNDO,L"Back to the log",logShown?-1:0},AREA_LINE,AREA_COMMAND(NEXTERROR),{0,4,OUTPUT,L"Hide Output",0}};
    switch(area_menu(lines,_countof(lines),x,y)) {
    case 1: SendMessageW(output,WM_COPY,0,0); break;
    case 2: SendMessageW(output,EM_SETSEL,0,-1); SetFocus(output); break;
    case 3: log_clear(); break;
    case 5: log_show(); break;
    case 4: command(OUTPUT); break;
    }
}
/* The title and the tab of a panel. */
static void title_menu(int id,POINT p) {
    AreaLine lines[]={{0,1,floating[id]?PIN_ICON:FLOAT_ICON,floating[id]?L"Dock":L"Float",0},{0,2,REMOVE,L"Hide",0},AREA_LINE,AREA_COMMAND(RESET)};
    int pick=area_menu(lines,_countof(lines),p.x,p.y);
    if(pick==1) dock_panel(id,!floating[id]); else if(pick==2) { hidden[id]=1; arrange(); }
}
static void tree_menu(int y,POINT p) {
    int j=treeTop+(y-uiExplorer_files.y)/26,all=tree_rows(); wchar_t file[MAX_PATH];
    if(hostFile>=0) { AreaLine lines[]={AREA_COMMAND(NEWPANE),AREA_COMMAND(NEWMENU),AREA_COMMAND(NEWBAR),AREA_COMMAND(NEWCOMMAND)}; area_menu(lines,_countof(lines),p.x,p.y); return; }
    if(closed) { AreaLine lines[]={AREA_COMMAND(NEW),AREA_COMMAND(OPEN),AREA_COMMAND(RECENT)}; area_menu(lines,_countof(lines),p.x,p.y); return; }
    if(y<uiExplorer_files.y || j<0 || j>=all) {
        int saved=disk_name(0,1,file);
        AreaLine lines[]={AREA_COMMAND(ADDFORM),AREA_COMMAND(PROJFILES),AREA_LINE,AREA_COMMAND(PROJSET),{0,1,OPEN,L"Show in folder",!saved},AREA_LINE,AREA_COMMAND(CLOSEPROJECT)};
        if(area_menu(lines,_countof(lines),p.x,p.y)==1) show_folder(file);
        return;
    }
    TreeRow r=tree[j]; int saved=disk_name(r.page,r.kind==ROW_EXTRA?3:r.part,file),form=r.kind!=ROW_EXTRA && !plain();
    AreaLine lines[]={{0,1,OPEN,L"Open",0},{0,2,CODE,L"View Code",form && r.part!=1?0:-1},{0,3,DESIGN+0,L"Form Designer",form && r.kind==TREE_FILE && r.part?0:-1},AREA_LINE,
        {0,4,RUN,L"Set as Startup Form",!form?-1:first==r.page+1},{0,5,REMOVE,L"Remove Form…",!form?-1:forms<2 || job || debugging()},{0,6,REMOVE,L"Remove from project",r.kind==ROW_EXTRA?0:-1},AREA_LINE,
        {0,7,COPY,L"Copy file name",r.kind==ROW_FORM?-1:0},{0,8,OPEN,L"Show in folder",!saved}};
    switch(area_menu(lines,_countof(lines),p.x,p.y)) {
    case 1: if(r.kind==ROW_EXTRA) open_extra(r.page); else goto_page(r.page,r.part); break;
    case 2: goto_page(r.page,1); break;
    case 3: goto_page(r.page,0); break;
    case 4: first=r.page+1; changed(); note(L"Startup form updated"); break;
    case 5: goto_page(r.page,0); if(active==r.page) command(REMOVEFORM); break;
    case 6: remove_extra(r.page); break;
    case 7: if(r.kind==ROW_EXTRA) copy_words(saved?file:extras[r.page].name); else { wchar_t name[40]; if(r.part) page_file(name,40,settings.kind,r.page,r.part); else swprintf_s(name,40,L"Form%d.form",r.page+1); copy_words(saved?file:name); } break;
    case 8: show_folder(file); break;
    }
}
static void toolbox_menu(int kind,int outline,POINT p) {
    if(outline) {
        AreaLine lines[]={AREA_COMMAND(EVENT),AREA_COMMAND(PANE0+PROPERTIES),AREA_COMMAND(MOREPROPS),AREA_LINE,AREA_COMMAND(DUP),AREA_COMMAND(REMOVE),AREA_LINE,AREA_COMMAND(FRONT),AREA_COMMAND(BACK)};
        area_menu(lines,_countof(lines),p.x,p.y); return;
    }
    if(kind<0) return;
    AreaLine lines[]={{0,1,INSERT0+kind,L"Add to the form",view || hostFile>=0},{0,2,GUIDE,L"Read about this control",0}};
    int pick=area_menu(lines,_countof(lines),p.x,p.y);
    if(pick==1) command(INSERT0+kind);
    if(pick==2) { wchar_t topic[80]; swprintf_s(topic,80,L"controls/%s",tools[kind].type); _wcslwr_s(topic,80); open_help(topic); }
}
static void panel_click(int id,int x,int y,int width,int height,int kind) {
    (void)width; POINT p={dip(x),dip(y)}; ClientToScreen(pane[id],&p);
    if(y<28) { title_menu(id,p); return; }
    if(id==PROJECT) tree_menu(y,p);
    else if(id==TOOLS) {
        int top=60+rows_for(height)*29+31,i=(y-top)/26+outlineStart-1;
        if(height>=380 && y>=top) { if(i>=-1 && i<doc.count) { select_item(i); if(i>=0) toolbox_menu(-1,1,p); } } else toolbox_menu(kind,0,p);
    } else if(id==LAYOUT) {
        AreaLine lines[]={{0,1,CENTERX,L"Center on the screen",0},{0,2,ALIGNTOP,L"Top left corner",0}}; int pick=area_menu(lines,_countof(lines),p.x,p.y);
        if(pick) { remember(); doc.startX=doc.startY=pick==1?50:0; changed(); }
    }
}
/* One property: change it, clear it or write its function. */
static void row_popup(int i,int x,int y) {
    const SheetRow *r=sheetRows[i]; POINT p={dip(x),dip(y)}; ClientToScreen(sheet,&p);
    char *at=row_value(r); int words=worded(r),bit=r->kind==CHECK || r->kind==UNCHECK;
    int set=words?*(wchar_t *)at!=0:bit?(*(int *)at&r->argument)!=0:*(int *)at!=0;
    AreaLine lines[]={{0,1,MOREPROPS,bit?L"Switch":L"Edit",0},{0,4,OPEN,L"Choose a file",r->kind==PICFILE?0:-1},{0,2,EVENT,L"Go to the function",r->kind==EVENTROW?0:-1},{0,3,UNDO,L"Reset",!set},AREA_LINE,AREA_COMMAND(OPTIONS)};
    switch(area_menu(lines,_countof(lines)-2,p.x,p.y)) {
    case 1: open_cell(i,0); break;
    case 2: row_handler(r); break;
    case 4: pick_file(r); break;
    case 3: set_row(r,0,L""); break;
    }
}
