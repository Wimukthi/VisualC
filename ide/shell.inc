static int layoutBar=1;
static void toggle_panel(int i,int reveal) {
    hidden[i]=reveal || panel_behind(i)?0:!hidden[i];
    if(!hidden[i]) raise_panel(i);
    arrange();
    if (!hidden[i]) { BringWindowToTop(pane[i]); SetFocus(pane[i]); }
}
static int checked(int);
#include "custom.inc"
static BOOL CALLBACK stop_window(HWND w,LPARAM pid) {
    DWORD id; GetWindowThreadProcessId(w,&id);
    if (id==(DWORD)pid && !GetWindow(w,GW_OWNER)) PostMessageW(w,WM_CLOSE,0,0);
    return TRUE;
}
static Widget *copied; /* Clipboard of controls. */
static int copiedCount;
/* A window can ignore or refuse the close request. Ask before ending the
   process, because that discards anything unsaved in the application. */
static int running(void);
static void stop_child(void) {
    log_line(L"Asked the program to close");
    EnumWindows(stop_window,GetProcessId(child));
    /* The window of a console program can belong to any process in it. */
    struct { JOBOBJECT_BASIC_PROCESS_ID_LIST list; ULONG_PTR more[63]; } all={0};
    if(childJob && QueryInformationJobObject(childJob,JobObjectBasicProcessIdList,&all,sizeof all,NULL))
        for(DWORD i=0;i<all.list.NumberOfProcessIdsInList;i++) EnumWindows(stop_window,(LPARAM)all.list.ProcessIdList[i]);
    SetTimer(frame,48,3000,NULL); note(L"Closing the application…");
}
static void stop_overdue(void) {
    KillTimer(frame,48);
    if(!running()) return;
    HANDLE target=child;
    if(vc_message(frame,L"The application is still running. End it now? Anything unsaved in it is lost.",L"Stop application",MB_YESNO|MB_DEFBUTTON2)==IDYES &&
       child==target && running()) { if(childJob) TerminateJobObject(childJob,1); TerminateProcess(child,1); }
}
static int running(void) { return child && WaitForSingleObject(child,0)==WAIT_TIMEOUT; }
/* All entry points, including keyboard shortcuts, pass through this gate.
   Disable application-only operations while editing the self-host project. */
static int enabled(int id) {
    if(closed) switch(id) {
    case NEW: case OPEN: case RECENT: case QUIT: case SELFPROJECT: case THEME: case OPTIONS: case ABOUT: case SHORTCUTS: case UPDATES: case GUIDE:
    case LESSONS: case TOOLBAR: case FORMATBAR: case RESET: case CUSTOMIZE: case PANE0+PROJECT: return 1;
    default: return 0;
    }
    if(id==CLOSEPROJECT) return !job && !debugging();
    if(id>=NEWPANE && id<=NEWCOMMAND) return hostFile>=0 && !job;
    if(hostFile>=0 && (id==PROJSET || id==ADDFORM || id==STARTFORM || id==EXPORT || id==SAVEAS ||
        id==MARK || id==DEBUGRUN || id==TYPEINFO || id==REFS || id==CHECKC || id==PARAMS || id==GOTODEF ||
        id==MOREPROPS || id==FORMOPTS || id==APPMENU || id==PROJFILES || id==REMOVEFORM)) return 0;
    /* Only projects with forms have a designer. A library cannot start. */
    if(plain() && (id==DESIGN || id==ADDFORM || id==REMOVEFORM || id==STARTFORM || id==NEXTFORM || id==PREVFORM || id==FORM || id==EVENT ||
        id==MOREPROPS || id==FORMOPTS || id==APPMENU || id==GRID || id==ZOOMIN || id==ZOOMOUT || id==FIT || id==PANE0+TOOLS || id==PANE0+PROPERTIES || id==PANE0+LAYOUT ||
        (id>=INSERT0 && id<INSERT0+NT))) return 0;
    if(id==DEBUGRUN && hostFile<0 && !runnable(settings.kind)) return 0;
    if (id==DEBUGRUN || (id==RUN && debugging())) return !job && !running() && (!debugging() || session.paused);
    if (id==STOP) return running() || debugging() || (job && !canceling);
    if (id==PAUSEAPP) return debugging() && !session.paused;
    if (id==STEP || id==INTO) return debugging() && session.paused;
    if (id==MARK) return view==1 && !debugging();
    if (id==PARAMS || id==REFS || id==FOLD || id==CONTRACT || id==EXPAND || id==COMPLETE) return view!=0;
    if ((debugging() || job) && (id==PROJSET || id==ADDFORM || id==STARTFORM || id==REBUILD || id==EXPORT)) return 0;
    if (id==REMOVEFORM) return forms>1 && !job && !debugging();
    if (id==REPLACETEXT || id==GOTOLINE || id==FIXIT || id==NEXTERROR) return view!=0;
    if (id==MOREPROPS) return !view;
    if (id==SELECTALL) return view || doc.count;
    if (id>=ALIGNLEFT && id<=SPREADY) return !view && picks()>(id==SPREADX || id==SPREADY?2:1);
    if (id==EVENT) return !view && (current() || hostFile<0);
    if (id==RUN || id==EXPORT) return !job && !running();
    if (id==REBUILD) return !job;
    if (id==UNDO || id==REDO) return view?(int)SendMessageW(app->source,id==UNDO?EM_CANUNDO:EM_CANREDO,0,0):(id==UNDO?nu:nr);
    if (id==CUT || id==COPY || id==REMOVE) return view || current();
    if (id==PASTE) return view || copiedCount;
    if (id==DUP || (id>=CENTERX && id<=BACK)) return !view && current();
    return 1;
}
static int checked(int id) {
    if(id>=EXT_BASE && id<EXT_BASE+numberedCount) return extension_checked(builtExtensions+id-EXT_BASE);
    if (id>=PANE0 && id<PANE0+4) return !hidden[id-PANE0] && (!plain() || id==PANE0+PROJECT);
    if(id==GRID && plain()) return 0;
    if (id>=DESIGN && id<=STATE) return id==DESIGN+view;
    return (id==FORMATBAR && layoutBar) || (id==GRID && grid>1) || (id==TOOLBAR && toolbar) || (id==OUTPUT && showlog);
}
#include "settings.inc"
#include "dialogs.inc"
/* The designer owns control selection and undo. When a code tab is active,
   forward editing commands to the code window, which keeps its own history. */
static INT_PTR CALLBACK bars_dialog(HWND,UINT,WPARAM,LPARAM);
static void command(int id) {
    if (!enabled(id)) return;
    if(id>=EXT_BASE && id<EXT_BASE+numberedCount) { invoke_extension(builtExtensions+id-EXT_BASE); return; }
    if (id>=PANE0 && id<PANE0+4) { toggle_panel(id-PANE0,0); return; }
    if (id>=INSERT0 && id<INSERT0+NT) {
        if(view) switch_view(0); if(view) return;
        add(id-INSERT0,24+doc.count%12*16,24+doc.count%12*16,NULL); return;
    }
    if (id>=DESIGN && id<=STATE) {
        if(hostFile>=0 && id==DESIGN) host_open(lastDesign);
        else switch_view(id-DESIGN);
        return;
    }
    if (view && (id==CUT || id==COPY || id==PASTE || id==REMOVE)) {
        SendMessageW(app->source,id==CUT?WM_CUT:id==COPY?WM_COPY:id==PASTE?WM_PASTE:WM_CLEAR,0,0); return;
    }
    switch (id) {
    case NEWPANE: create_surface(EXT_PANE); return;
    case NEWMENU: create_surface(EXT_MENU); return;
    case NEWBAR: create_surface(EXT_BAR); return;
    case NEWCOMMAND: create_surface(EXT_COMMAND); return;
    case SELFPROJECT: open_self(); return;
    case QUICKFIND: quick_find(); return;
    case FINDNEXT: if(view) find_next(0); else quick_find(); return;
    case FOLD: case CONTRACT: case EXPAND: outline_action(id==FOLD?0:id==CONTRACT?1:-1,caret()); return;
    case PROJSET: DialogBoxW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(102),frame,settings_dialog); break;
    case NEW: show_dialog(113,new_dialog); break;
    case OPEN: open_click(app); break;
    case CLOSEPROJECT: close_project(); return;
    case CUSTOMIZE: show_dialog(115,bars_dialog); break;
    case SAVE: case SAVEAS: save_project(id==SAVEAS); break;
    case QUIT: PostMessageW(frame,WM_CLOSE,0,0); break;
    case EXPORT: start_build(0); buildOnly=job!=NULL; break;
    case UNDO: undo_click(app); break;
    case REDO: redo_click(app); break;
    case CUT: case COPY: copy_items(); if (id==CUT) erase(); break;
    case PASTE: paste_items(copied,copiedCount); break;
    case DUP: duplicate_items(); break;
    case MOREPROPS: if(current()) { show_dialog(106,control_dialog); break; } /* fall through */
    case FORMOPTS: show_dialog(107,form_dialog); break;
    case APPMENU: show_dialog(108,menus_dialog); break;
    case PROJFILES: files_menu(); break;
    case REMOVEFORM: remove_form(); break;
    case CLOSETAB: close_current_tab(); return;
    case FUNCTIONS: show_dialog(111,functions_dialog); return;
    case FINDALL: find_in_project(); return;
    case FIXIT: fix_problem(); return;
    case NEXTERROR: next_problem(); return;
    case RECENT: recent_menu(); break;
    case REPLACETEXT: quick_replace(); return;
    case GOTOLINE: { int row=(int)show_dialog(109,goto_dialog); if(row>0) goto_line(row); return; }
    case SELECTALL:
        if(view) { SendMessageW(app->source,EM_SETSEL,0,-1); return; }
        for(int i=0;i<doc.count;i++) doc.controls[i].picked=1;
        if(!current()) doc.sel=doc.count-1;
        sync_props(); break;
    case ALIGNLEFT: case ALIGNRIGHT: case ALIGNTOP: case ALIGNBOTTOM:
    case SAMEWIDTH: case SAMEHEIGHT: case SPREADX: case SPREADY: align_items(id); break;
    case REMOVE: erase(); break;
    case FORM: switch_view(0); select_item(-1); toggle_panel(PROPERTIES,1); break;
    case EVENT: open_event(); break;
    case OUTPUT: showlog=!showlog; arrange(); break;
    case FORMATBAR: layoutBar=!layoutBar; arrange(); break;
    case TOOLBAR: toolbar=!toolbar; arrange(); break;
    case GRID: grid=grid>1?1:(int)options.gridSize; break;
    case CENTERX: case CENTERY: center_items(id==CENTERX); break;
    case FRONT: case BACK: restack_items(id==FRONT); break;
    case ZOOMIN: case ZOOMOUT: case FIT:
        zoomMode=id==FIT?100:clamp(zoomMode+(id==ZOOMIN?25:-25),50,250); metrics(); break;
    case ADDFORM: add_form(); break;
    case STARTFORM: first=active+1; changed(); note(L"Startup form updated"); break;
    case NEXTFORM: if(hostFile>=0) { host_open((hostFile+1)%HOST_COUNT); return; } goto_page((active+1)%forms,0); break;
    case PREVFORM: if(hostFile>=0) { host_open((hostFile+HOST_COUNT-1)%HOST_COUNT); return; } goto_page((active+forms-1)%forms,0); break;
    case PARAMS: case REFS: semantic_query(id==PARAMS?VC_PARAMS:VC_REFS); break;
    case TYPEINFO: case GOTODEF: case CHECKC: semantic_query(id==CHECKC?VC_CHECK:id==TYPEINFO?VC_INFO:VC_DEFINITION); break;
    case COMPLETE: SetFocus(app->source); complete(1); break;
    case MARK: toggle_breakpoint(); break;
    case DEBUGRUN: debug_action(DBG_RESUME); break;
    case STEP: debug_action(DBG_STEP); break;
    case INTO: debug_action(DBG_INTO); break;
    case PAUSEAPP: debug_action(DBG_PAUSE); break;
    case RUN: if(hostFile>=0) { host_build(1); return; } if (debugging() || (nbreak && runnable(settings.kind))) debug_action(DBG_RESUME); else run_click(app); break;
    case STOP: if (debugging()) debug_action(DBG_END);
        else if(job) { canceling=1; cancel_build(); note(L"Canceling the build…"); }
        else stop_child();
        break;
    case REBUILD: if(hostFile>=0) host_build(0); else build_click(app); break;
    case THEME: theme_click(app); break;
    case RESET:
        memset(barHidden,0,customBarCount*sizeof *barHidden);
        toolbar=layoutBar=1; projectFold=0; showlog=0; zoomMode=100;
        default_docks(); nameWidth=helpHeight=toolShare=0;
        for (int i=0;i<PANELS;i++) { hidden[i]=0; dock_panel(i,0); }
        default_docks(); arrange(); break;
    case SHORTCUTS: vc_message(frame,L"F5  Run     F7  Design / Code     F9  Breakpoint\nCtrl+F  Find     Ctrl+H  Replace     Ctrl+G  Go to line\nCtrl+Shift+H  Find and replace in the project\nCtrl+Space  Complete     Shift+F12  References\nCtrl+Enter  More properties     Ctrl+Click  Select several\nCtrl+Shift+M  Fold     Ctrl+Shift+U  Expand all\nF8  Next problem     Ctrl+.  Quick fix     F2  Built-in functions\nAlt+Enter  Project Properties     Ctrl+,  Settings\nF4  Properties     Ctrl+T  Toolbox     Ctrl+R  Project Explorer",L"VisualC shortcuts",MB_OK); break;
    case ABOUT: DialogBoxW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(104),frame,about_dialog); break;
    case OPTIONS: show_dialog(103,options_dialog); break;
    case UPDATES: check_updates(1); break;
    case GUIDE: open_help(NULL); break;
    case LESSONS: open_lessons(); return;
    }
    redraw();
}
/* The documentation is one page on disk. A browser drops the part behind #
   when Windows opens a file, so a small page forwards to the topic. */
static int help_file(wchar_t *out) {
    for(int pass=0;pass<2;pass++) {
        wchar_t root[MAX_PATH]=L"";
        if(!pass) { if(!GetModuleFileNameW(NULL,root,MAX_PATH)) continue; for(int i=0;i<3;i++) { wchar_t *slash=wcsrchr(root,'\\'); if(slash) *slash=0; } }
        else {
            FILE *f=_wfopen(L"build\\install.path",L"rb"); if(!f) return 0;
            size_t n=fread(root,sizeof(wchar_t),MAX_PATH-1,f); fclose(f); root[n]=0;
        }
        if(wcslen(root)>MAX_PATH-20) continue;
        swprintf_s(out,MAX_PATH,L"%s\\docs\\help.html",root);
        if(GetFileAttributesW(out)!=INVALID_FILE_ATTRIBUTES) return 1;
    }
    return 0;
}
static int help_link(PCWSTR topic,wchar_t *file) {
    wchar_t page[MAX_PATH],text[1200],url[900]; int n=0;
    if(!help_file(page)) return 0;
    for(PCWSTR p=page;*p && n<880;p++) {
        if(*p=='\\') url[n++]='/';
        else if(*p==' ' || *p=='#' || *p=='%' || *p=='\'' || *p=='&') { swprintf_s(url+n,900-n,L"%%%02X",*p); n+=3; }
        else url[n++]=*p;
    }
    url[n]=0; CreateDirectoryW(jobdir,NULL);
    swprintf_s(text,1200,L"<!DOCTYPE html><meta charset=utf-8><title>VisualC</title><script>location.replace('file:///%s#%s')</script>",url,topic?topic:L"");
    swprintf_s(file,MAX_PATH,L"%s\\help.html",jobdir);
    return write_file(file,text);
}
static void open_help(PCWSTR topic) {
    wchar_t file[MAX_PATH],full[MAX_PATH];
    if(help_link(topic,file) && GetFullPathNameW(file,MAX_PATH,full,NULL) && (INT_PTR)ShellExecuteW(frame,L"open",full,NULL,NULL,SW_SHOWNORMAL)>32) return;
    ShellExecuteW(frame,L"open",L"https://github.com/Wimukthi/VisualC/tree/main/docs",NULL,NULL,SW_SHOWNORMAL);
}
/* F1 explains what is selected. */
static void help_here(void) {
    wchar_t topic[80]; Widget *a=current();
    if(browse_word()) { command(FUNCTIONS); return; }
    if(!view && hostFile<0 && a) { swprintf_s(topic,80,L"controls/%s",a->kind); _wcslwr_s(topic,80); open_help(topic); }
    else open_help(view?L"code-editor":NULL);
}
#include "icons.inc"
/* The menu captions can differ from the catalog. Resolve the first
   visible name once so pointer movement never scans all menu rows. */
static int *menuLeft,visibleMenus;
static const Action **actionById;
static void index_actions(void) {
    actionById=shell_memory(EXT_BASE+surfaceCount,sizeof *actionById);
    menuLeft=shell_memory(MENU_COUNT+1,sizeof *menuLeft);
    for(int i=0;i<MENU_COUNT;i++) for(const Action *a=menus[i].actions;a->id;a++) {
        if(a->id>0 && a->id<(EXT_BASE+surfaceCount) && !actionById[a->id])
            actionById[a->id]=a;
    }
    for(size_t i=0;i<_countof(catalog);i++) {
        const Action *a=&catalog[i].action;
        if(a->id>0 && a->id<(EXT_BASE+surfaceCount) && !actionById[a->id]) actionById[a->id]=a;
    }
}
static const Action *lookup(int id) {
    return id>0 && id<(EXT_BASE+surfaceCount)?actionById[id]:NULL;
}
/* Cache measured headings at font or DPI changes. Mouse tracking only
   compares integers. The rightmost chevron exposes clipped headings. */

static int menu_x(int index) { return menuLeft[index]; }
static void measure_chrome(void) {
    HDC dc=GetDC(frame); HGDIOBJ old=SelectObject(dc,ui);
    SIZE size={0};
    menuLeft[0]=38;
    for(int i=0;i<MENU_COUNT;i++) {
        GetTextExtentPoint32W(dc,menus[i].name,(int)wcslen(menus[i].name),&size);
        menuLeft[i+1]=menuLeft[i]+(menus[i].width?menus[i].width:clamp(logical(size.cx)+24,52,220));
    }
    for(int i=0;i<customBarCount;i++) {
        PCWSTR title=extraBar[i]->box.text;
        GetTextExtentPoint32W(dc,title,(int)wcslen(title),&size);
        stripTitle[i]=extraBar[i]->role>=0?0:clamp(logical(size.cx)+42,90,210);
    }
    SelectObject(dc,old); ReleaseDC(frame,dc);
}
static int menu_at(int x) {
    for(int i=0;i<visibleMenus;i++) if(x>=menu_x(i) && x<menu_x(i+1)) return i;
    return -1;
}
/* Both the source project's Project menu and Explorer use these same
   creation actions. Their IDs live only for the synchronous menu call. */
static void append_creators(HMENU menu) {
    int count=0;
    for(const Action *a=projectActions;a->id;a++) if(a->id>=NEWPANE && a->id<=NEWCOMMAND) {
        AppendMenuW(menu,MF_OWNERDRAW|(enabled(a->id)?0:MF_GRAYED),CREATE_BASE+a->id,(PCWSTR)a);
        count++;
    }
    if(count) AppendMenuW(menu,MF_SEPARATOR|MF_OWNERDRAW,0,NULL);
}
/* Owner-drawn items borrow pointers to immutable Action records. The
   popup is synchronous, so destroy its native resources before dispatching
   commands that may open another modal window. */
static void action_popup(const Action *list,int x,int y) {
    HMENU menu=CreatePopupMenu();
    HBRUSH brush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush};
    SetMenuInfo(menu,&info);
    /* A long menu stands in two columns, so it fits a small screen. */
    int count=0,at=0; while(list[count].id) count++;
    for (const Action *a=list;a->id;a++,at++) {
        if(hostFile<0 && a->id>=NEWPANE && a->id<=NEWCOMMAND) continue;
        if (a->id<0) AppendMenuW(menu,MF_SEPARATOR|MF_OWNERDRAW,0,NULL);
        else AppendMenuW(menu,MF_OWNERDRAW|(enabled(a->id)?0:MF_GRAYED)|(count>24 && at==(count+1)/2?MF_MENUBARBREAK:0),a->id,(PCWSTR)a);
    }
    int id=track_menu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,x,y);
    DestroyMenu(menu); DeleteObject(brush); menuHot=-1;
    if (id) command(id);
    InvalidateRect(header,NULL,FALSE);
}
static void popup(int index,int x,int y) { action_popup(menus[index].actions,x,y); }
static void more_menus(void) {
    HMENU root=CreatePopupMenu();
    Action *items=calloc(MENU_COUNT,sizeof *items);
    if(!items) { DestroyMenu(root); return; }
    HBRUSH brush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush}; SetMenuInfo(root,&info);
    for(int i=visibleMenus;i<MENU_COUNT;i++) {
        items[i]=(Action){DESIGN,menus[i].name,NULL};
        AppendMenuW(root,MF_OWNERDRAW,i+1,(PCWSTR)&items[i]);
    }
    POINT pt={dip(fullWidth-34),dip(30)}; ClientToScreen(header,&pt);
    int pick=track_menu(root,TPM_RETURNCMD|TPM_RIGHTALIGN,pt.x,pt.y);
    DestroyMenu(root); DeleteObject(brush); free(items);
    if(pick) popup(pick-1,pt.x,pt.y);
}
static void more_strips(void) {
    HMENU menu=CreatePopupMenu();
    Action *items=calloc(customBarCount,sizeof *items);
    if(!items) { DestroyMenu(menu); return; }
    HBRUSH brush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush}; SetMenuInfo(menu,&info);
    for(int i=0;i<customBarCount;i++) if(stripTop[i]==-2) {
        items[i]=(Action){TOOLBAR,extraBar[i]->box.text,NULL};
        AppendMenuW(menu,MF_OWNERDRAW,i+1,(PCWSTR)&items[i]);
    }
    POINT pt={dip(fullWidth-36),dip(overflowTop+34)}; ClientToScreen(header,&pt);
    int pick=track_menu(menu,TPM_RETURNCMD|TPM_RIGHTALIGN,pt.x,pt.y);
    DestroyMenu(menu); DeleteObject(brush);
    free(items);
    if(pick) action_popup(bar_actions(pick-1),pt.x,pt.y);
}
static WNDPROC oldEditor;
static LRESULT CALLBACK editor_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_CONTEXTMENU) {
        POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        if(pt.x==-1 && pt.y==-1) {
            SendMessageW(w,EM_POSFROMCHAR,(WPARAM)&pt,caret());
            pt.y+=dip(19); ClientToScreen(w,&pt);
        } else {
            POINT client=pt; ScreenToClient(w,&client);
            int pos=(int)SendMessageW(w,EM_CHARFROMPOS,0,(LPARAM)&client);
            CHARRANGE sel; SendMessageW(w,EM_EXGETSEL,0,(LPARAM)&sel);
            if(pos>=0 && (pos<sel.cpMin || pos>=sel.cpMax)) SendMessageW(w,EM_SETSEL,pos,pos);
        }
        SetFocus(w); KillTimer(frame,45); revision++; ShowWindow(completion,SW_HIDE);
        popup(MENU_COUNT+1,pt.x,pt.y); return 0;
    }
    if(msg==WM_RBUTTONUP) {
        POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}; ClientToScreen(w,&pt);
        return SendMessageW(w,WM_CONTEXTMENU,(WPARAM)w,MAKELPARAM(pt.x,pt.y));
    }
    if(msg==WM_MOUSEMOVE) editor_hover(w,lp);
    if(msg==WM_KEYUP || msg==WM_LBUTTONUP || msg==EM_SETSEL) nav_soon();
    return CallWindowProcW(oldEditor,w,msg,wp,lp);
}
#include "menus.inc"
#include "bars.inc"
static void damage_chrome(HWND w,int m,int b) {
    if (m>=0) damage(w,menu_x(m),0,menu_x(m+1)-menu_x(m),30);
    if(customBarCount && b>0 && b<(EXT_BASE+surfaceCount))
        for(int n=stripHead[b];n;n=stripButtons[n].next) {
            const StripButton *item=stripButtons+n;
            damage(w,item->x,stripTop[item->strip],item->width,34);
        }
}
static LRESULT CALLBACK chrome_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    switch(msg) {
    case WM_MEASUREITEM: {
        MEASUREITEMSTRUCT *m=(void *)lp;
        const Action *a=(const Action *)m->itemData;
        m->itemHeight=dip(a?a->h?a->h:29:9); m->itemWidth=dip(a && a->w?a->w:324); return TRUE;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *d=(void *)lp;
        const Action *a=(void *)d->itemData;
        HDC dc=d->hDC; int old=SaveDC(dc);
        SetViewportOrgEx(dc,d->rcItem.left,d->rcItem.top,NULL); SetBkMode(dc,TRANSPARENT);
        int width=logical(d->rcItem.right-d->rcItem.left);
        int height=logical(d->rcItem.bottom-d->rcItem.top);
        if(!a) { box(dc,0,0,width,height,panel); box(dc,8,height/2,width-16,1,line); RestoreDC(dc,old); return TRUE; }
        box(dc,0,0,width,height,(d->itemState&ODS_SELECTED)?tile:panel);
        COLORREF c=(d->itemState&ODS_DISABLED)?muted:ink;
        if(a->id<0) flat(dc,0,0,32,height,-a->id,!(d->itemState&ODS_DISABLED));
        else if (checked(a->id)) label(dc,0,0,32,height,L"✓",blue,3);
        else flat(dc,0,0,32,height,a->id,!(d->itemState&ODS_DISABLED));
        label(dc,36,0,width-(a->key&&*a->key?171:42),height,a->name,c,0);
        if (a->key) label(dc,width-136,0,134,height,a->key,muted,1);
        RestoreDC(dc,old); return TRUE;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps);
        HDC dc=begin_buffer(&chromeBuffer,target,ps.rcPaint);
        SetBkMode(dc,TRANSPARENT);
        box(dc,0,0,fullWidth,fullHeight,panel);
        if (ps.rcPaint.left<dip(36) && ps.rcPaint.top<dip(30)) {
            HICON mark=(HICON)SendMessageW(GetAncestor(w,GA_ROOT),WM_GETICON,ICON_BIG,0);
            if (mark) DrawIconEx(dc,dip(6),dip(1),mark,dip(28),dip(28),0,NULL,DI_NORMAL);
        }
        visibleMenus=MENU_COUNT;
        if(menuLeft[MENU_COUNT]>fullWidth) {
            while(visibleMenus && menuLeft[visibleMenus]>fullWidth-34) visibleMenus--;
            label(dc,fullWidth-34,0,34,30,L"»",blue,3);
        }
        for (int i=0;i<visibleMenus;i++) {
            if (menuHot==i) box(dc,menu_x(i),0,menu_x(i+1)-menu_x(i),30,tile);
            label(dc,menu_x(i),0,menu_x(i+1)-menu_x(i),30,menus[i].name,ink,1);
        }
        box(dc,0,29,fullWidth,1,line);
        if (toolbar || layoutBar) {
            box(dc,0,30,fullWidth,fullHeight-30,blend(ink,panel,9));
            if (fullWidth>1390) label(dc,fullWidth-226,31,214,34,job?L"Building…":debugging()?L"Debugging":running()?L"Running":settings.optimize==1?L"Size    /    C17    /    x64":settings.optimize==2?L"No optimization   /   x64":L"Speed    /    C17    /    x64",muted,1);
            /* The toolbar has a shade of its own, and a strong line ends it. */
            RECT all; GetClientRect(w,&all); int end=logical(all.bottom);
            box(dc,0,end-2,fullWidth,2,blend(ink,panel,38));
        }
        custom_strip(dc,0,0,NULL);
        present_buffer(&chromeBuffer,dc,target,ps.rcPaint);
        EndPaint(w,&ps); return 0;
    }
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,w,0}; TrackMouseEvent(&track);
        int mh=y<30?menu_at(x):-1,bh=y<30?-1:custom_strip(NULL,x,y,NULL);
        if (mh!=menuHot || bh!=barHot) {
            damage_chrome(w,menuHot,barHot); damage_chrome(w,mh,bh);
            menuHot=mh; barHot=bh;
            if (bh>0) {
                const Action *action=lookup(bh);
                if(!action) return 0;
                wchar_t text[320];
                const struct CommandInfo *info=NULL; static wchar_t tip[400];
                for(size_t i=0;i<_countof(catalog);i++) if(catalog[i].action.id==bh) info=catalog+i;
                swprintf_s(text,320,L"%s    %s",action->name,action->key?action->key:L"");
                note(text);
                swprintf_s(tip,400,L"%s%s%s%s\r\n%s",action->name,action->key && *action->key?L"   (":L"",action->key?action->key:L"",action->key && *action->key?L")":L"",info?info->help:L"");
                hide_tip(); hover_tip(w,tip,3000+bh);
            }
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        hide_tip();
        if (barHot>0) note(job?L"Building…":running()?L"Running   •   Shift+F5 to stop":L"Ready    •    F1  Shortcuts    |    F7  Design / Code    |    F5  Run");
        damage_chrome(w,menuHot,barHot); menuHot=barHot=-1; return 0;
    case WM_RBUTTONUP: bar_menu(x,y); return 0;
    case WM_LBUTTONDOWN:
        if (selectedProp>=0) commit(selectedProp);
        if (y<30) { int i=menu_at(x); if (i>=0) menu_open(i);
            else if(visibleMenus<MENU_COUNT && x>=fullWidth-34) more_menus();
        } else {
            int open=-1;
            int id=custom_strip(NULL,x,y,&open);
            if(id>0) command(id);
            else if(open==customBarCount) more_strips();
            else if(open>=0) {
                POINT pt={dip(stripLeft[open]),dip(stripTop[open]+34)}; ClientToScreen(header,&pt);
                action_popup(bar_actions(open),pt.x,pt.y);
            }
        }
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
