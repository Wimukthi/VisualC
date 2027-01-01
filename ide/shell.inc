/* One command table drives the menu bar, context menu and standard toolbar. */
enum {
    NEW=1,OPEN,SAVE,SAVEAS,EXPORT,QUIT,UNDO,REDO,CUT,COPY,PASTE,DUP,REMOVE,
    DESIGN,CODE,STATE,EVENT,OUTPUT,TOOLBAR,GRID,CENTERX,CENTERY,FRONT,BACK,
    RUN,STOP,REBUILD,THEME,RESET,ABOUT,SHORTCUTS,FORM,ZOOMIN,ZOOMOUT,FIT,FORMATBAR,
    ADDFORM,NEXTFORM,PREVFORM,STARTFORM,DEBUGRUN,MARK,STEP,INTO,PAUSEAPP,COMPLETE,
    PANE0=50,CHECKC=54,TYPEINFO,GOTODEF,PROJSET,FOLD,CONTRACT,INSERT0=60,EXPAND=90,PARAMS,REFS,QUICKFIND,FINDNEXT,OPTIONS,UPDATES,GUIDE,SELFPROJECT
};
typedef struct { int id; PCWSTR name,key; } Action;
static const Action fileMenu[]={
    {SELFPROJECT,L"Open VisualC Source",L"Ctrl+Shift+V"},{-1},
    {NEW,L"New Project",L"Ctrl+N"},{OPEN,L"Open Project…",L"Ctrl+O"},
    {SAVE,L"Save Project",L"Ctrl+S"},{SAVEAS,L"Save Project As…",L"Ctrl+Shift+S"},
    {-1},{EXPORT,L"Make Application.exe…",L""},{-1},{QUIT,L"Exit",L"Alt+F4"},{0}};
static const Action editMenu[]={
    {UNDO,L"Undo",L"Ctrl+Z"},{REDO,L"Redo",L"Ctrl+Y"},{-1},
    {CUT,L"Cut",L"Ctrl+X"},{COPY,L"Copy",L"Ctrl+C"},
    {PASTE,L"Paste",L"Ctrl+V"},{DUP,L"Duplicate",L"Ctrl+D"},
    {REMOVE,L"Delete",L"Del"},{-1},
    {QUICKFIND,L"Find…",L"Ctrl+F"},{FINDNEXT,L"Find Next",L"F3"},{-1},
    {FOLD,L"Toggle Block",L"Ctrl+Shift+M"},{CONTRACT,L"Fold Definitions",L"Ctrl+Shift+F"},
    {EXPAND,L"Expand All",L"Ctrl+Shift+U"},{0}};
static const Action viewMenu[]={
    {DESIGN,L"Form Designer",L"Shift+F7"},{CODE,L"View Code",L"F7"},
    {STATE,L"State Header",L""},{-1},
    {PANE0,L"Toolbox",L"Ctrl+T"},{PANE0+1,L"Project Explorer",L"Ctrl+R"},
    {PANE0+2,L"Properties Window",L"F4"},{PANE0+3,L"Form Layout",L""},
    {OUTPUT,L"Output",L"Ctrl+L"},{TOOLBAR,L"Standard Toolbar"},{FORMATBAR,L"Layout Toolbar"},{0}};
static const Action projectMenu[]={
    {PROJSET,L"Project Properties…",L"Alt+Enter"},{-1},
    {ADDFORM,L"Add Form",L"Ctrl+M"},{NEXTFORM,L"Next Form",L"Ctrl+PgDn"},{PREVFORM,L"Previous Form",L"Ctrl+PgUp"},{STARTFORM,L"Set as Startup Form"},{-1},
    {FORM,L"Form Properties",L""},{EVENT,L"Default Event",L"Enter"},
    {-1},{STATE,L"Edit MainState"},{EXPORT,L"Make Application.exe…"},{0}};
static const Action insertMenu[]={
    {60,L"Button"},{61,L"Label"},{62,L"TextBox"},{63,L"CheckBox"},
    {64,L"Radio Button"},{65,L"ComboBox"},{66,L"ListBox"},{67,L"Multiline Text"},
    {68,L"Frame"},{69,L"PictureBox"},{70,L"Image"},{71,L"HScrollBar"},{72,L"VScrollBar"},{73,L"Timer"},{74,L"DriveListBox"},{75,L"DirListBox"},{76,L"FileListBox"},{77,L"Shape"},{78,L"Line"},{79,L"Data"},{80,L"OLE"},{81,L"ActiveX"},{0}};
static const Action formatMenu[]={
    {CENTERX,L"Center Horizontally",L""},{CENTERY,L"Center Vertically",L""},{-1},
    {FRONT,L"Bring to Front",L""},{BACK,L"Send to Back",L""},{-1},{GRID,L"Snap to Grid",L""},
    {ZOOMIN,L"Zoom In",L"Ctrl++"},{ZOOMOUT,L"Zoom Out",L"Ctrl+−"},
    {FIT,L"Actual Size"},{0}};
static const Action runMenu[]={{RUN,L"Start",L"F5"},{STOP,L"Stop",L"Shift+F5"},
    {-1},{REBUILD,L"Rebuild VisualC"},{0}};
static const Action debugMenu[]={{DEBUGRUN,L"Debug / Continue",L"Ctrl+F5"},{MARK,L"Toggle Breakpoint",L"F9"},
    {STEP,L"Step Over",L"F10"},{INTO,L"Step Into",L"F11"},{PAUSEAPP,L"Pause"},{STOP,L"Stop Debugging",L"Shift+F5"},{0}};
static const Action toolsMenu[]={{OPTIONS,L"Settings…",L"Ctrl+,"},{-1},{COMPLETE,L"Complete Symbol",L"Ctrl+Space"},{PARAMS,L"Parameter Info",L"Ctrl+Shift+Space"},{REFS,L"Find References",L"Shift+F12"},{TYPEINFO,L"Symbol Type",L"Ctrl+K"},{GOTODEF,L"Go to Definition",L"F12"},{CHECKC,L"Check C",L"Ctrl+Shift+D"},{THEME,L"Cycle Theme",L""},{GRID,L"Snap to Grid"},{0}};
static const Action windowMenu[]={{DESIGN,L"Main.form"},{CODE,L"Main.c"},{STATE,L"state.h"},
    {-1},{RESET,L"Reset Window Layout"},{0}};
static const Action helpMenu[]={{GUIDE,L"VisualC Guide"},{UPDATES,L"Check for Updates…"},{SHORTCUTS,L"Keyboard Shortcuts",L"F1"},{ABOUT,L"About VisualC"},{0}};
static const Action contextMenu[]={{EVENT,L"View Default Event"},{-1},{CUT,L"Cut"},{COPY,L"Copy"},
    {PASTE,L"Paste"},{DUP,L"Duplicate"},{REMOVE,L"Delete"},{-1},{FRONT,L"Bring to Front"},
    {BACK,L"Send to Back"},{PANE0+2,L"Properties",L"F4"},{0}};
static const Action editorMenu[]={
    {GOTODEF,L"Go to Definition",L"F12"},{REFS,L"Find References",L"Shift+F12"},
    {TYPEINFO,L"Symbol Type",L"Ctrl+K"},{PARAMS,L"Parameter Info",L"Ctrl+Shift+Space"},
    {COMPLETE,L"Complete Symbol",L"Ctrl+Space"},{-1},
    {QUICKFIND,L"Find…",L"Ctrl+F"},{FOLD,L"Toggle Block",L"Ctrl+Shift+M"},
    {MARK,L"Toggle Breakpoint",L"F9"},{-1},
    {CUT,L"Cut",L"Ctrl+X"},{COPY,L"Copy",L"Ctrl+C"},{PASTE,L"Paste",L"Ctrl+V"},{0}};
static const struct Menu { PCWSTR name; int width; const Action *actions; } menus[]={
    {L"File",48,fileMenu},{L"Edit",48,editMenu},{L"View",56,viewMenu},{L"Project",73,projectMenu},
    {L"Insert",61,insertMenu},{L"Format",71,formatMenu},{L"Run",48,runMenu},
    {L"Debug",66,debugMenu},{L"Tools",58,toolsMenu},{L"Window",81,windowMenu},{L"Help",54,helpMenu},{NULL,0,contextMenu},{NULL,0,editorMenu}};
static const int bar[]={NEW,OPEN,SAVE,0,CUT,COPY,PASTE,0,UNDO,REDO,0,RUN,STOP,MARK,PAUSEAPP,STEP,INTO,0,DESIGN,CODE,
    0,PANE0,PANE0+1,PANE0+2,PANE0+3,OUTPUT,0,THEME,0,GRID,CENTERX,CENTERY,FRONT,BACK,ZOOMIN,ZOOMOUT};
static int layoutBar=1;
static Widget copied;
static int hasCopy;
static void dock_panel(int id,int detach);
static void toggle_panel(int i,int reveal) {
    hidden[i]=reveal?0:!hidden[i]; arrange();
    if (!hidden[i]) { BringWindowToTop(pane[i]); SetFocus(pane[i]); }
}
static BOOL CALLBACK stop_window(HWND w,LPARAM pid) {
    DWORD id; GetWindowThreadProcessId(w,&id);
    if (id==(DWORD)pid && !GetWindow(w,GW_OWNER)) PostMessageW(w,WM_CLOSE,0,0);
    return TRUE;
}
static int running(void) { return child && WaitForSingleObject(child,0)==WAIT_TIMEOUT; }
static int enabled(int id) {
    if(hostFile>=0 && (id==PROJSET || id==ADDFORM || id==STARTFORM || id==EXPORT || id==SAVEAS ||
        id==MARK || id==DEBUGRUN || id==EVENT || id==TYPEINFO || id==REFS || id==CHECKC || id==PARAMS || id==GOTODEF)) return 0;
    if (id==DEBUGRUN || (id==RUN && debugging())) return !job && !running() && (!debugging() || session.paused);
    if (id==STOP) return running() || debugging();
    if (id==PAUSEAPP) return debugging() && !session.paused;
    if (id==STEP || id==INTO) return debugging() && session.paused;
    if (id==MARK) return view==1 && !debugging();
    if (id==PARAMS || id==REFS || id==FOLD || id==CONTRACT || id==EXPAND || id==COMPLETE) return view!=0;
    if ((debugging() || job) && (id==PROJSET || id==ADDFORM || id==STARTFORM || id==REBUILD || id==EXPORT)) return 0;
    if (id==RUN || id==EXPORT) return !job && !running();
    if (id==REBUILD) return !job;
    if (id==UNDO || id==REDO) return view?(int)SendMessageW(app->source,id==UNDO?EM_CANUNDO:EM_CANREDO,0,0):(id==UNDO?nu:nr);
    if (id==CUT || id==COPY || id==REMOVE) return view || current();
    if (id==PASTE) return view || hasCopy;
    if (id==DUP || id==EVENT || (id>=CENTERX && id<=BACK)) return !view && current();
    return 1;
}
static int checked(int id) {
    if (id>=PANE0 && id<PANE0+4) return !hidden[id-PANE0];
    if (id>=DESIGN && id<=STATE) return id==DESIGN+view;
    return (id==FORMATBAR && layoutBar) || (id==GRID && grid>1) || (id==TOOLBAR && toolbar) || (id==OUTPUT && showlog);
}
#include "settings.inc"
static void command(int id) {
    if (!enabled(id)) return;
    Widget *a=current();
    if (id>=PANE0 && id<PANE0+4) { toggle_panel(id-PANE0,0); return; }
    if (id>=INSERT0 && id<INSERT0+NT) {
        switch_view(0); add(id-INSERT0,24+doc.count%12*16,24+doc.count%12*16,NULL); return;
    }
    if (id>=DESIGN && id<=STATE) { switch_view(id-DESIGN); return; }
    if (view && (id==CUT || id==COPY || id==PASTE || id==REMOVE)) {
        SendMessageW(app->source,id==CUT?WM_CUT:id==COPY?WM_COPY:id==PASTE?WM_PASTE:WM_CLEAR,0,0); return;
    }
    switch (id) {
    case SELFPROJECT: open_self(); return;
    case QUICKFIND: quick_find(); return;
    case FINDNEXT: if(view) find_next(0); else quick_find(); return;
    case FOLD: case CONTRACT: case EXPAND: outline_action(id==FOLD?0:id==CONTRACT?1:-1,caret()); return;
    case PROJSET: DialogBoxW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(102),frame,settings_dialog); break;
    case NEW: new_click(app); break;
    case OPEN: open_click(app); break;
    case SAVE: case SAVEAS: save_project(id==SAVEAS); break;
    case QUIT: PostMessageW(frame,WM_CLOSE,0,0); break;
    case EXPORT: start_build(0); buildOnly=job!=NULL; break;
    case UNDO: undo_click(app); break;
    case REDO: redo_click(app); break;
    case CUT: case COPY: copied=*a; hasCopy=1; if (id==CUT) erase(); break;
    case PASTE: add(type_of(copied.kind),copied.x+16,copied.y+16,&copied); break;
    case DUP: add(type_of(a->kind),a->x+16,a->y+16,a); break;
    case REMOVE: erase(); break;
    case FORM: switch_view(0); select_item(-1); toggle_panel(PROPERTIES,1); break;
    case EVENT: open_event(); break;
    case OUTPUT: showlog=!showlog; arrange(); break;
    case FORMATBAR: layoutBar=!layoutBar; arrange(); break;
    case TOOLBAR: toolbar=!toolbar; arrange(); break;
    case GRID: grid=grid>1?1:(int)options.gridSize; break;
    case CENTERX: case CENTERY:
        remember();
        if (id==CENTERX) a->x=(doc.width-a->w)/2; else a->y=(doc.height-a->h)/2;
        changed(); break;
    case FRONT: case BACK: {
        remember(); Widget tmp=*a;
        if (id==FRONT) {
            memmove(a,a+1,(doc.count-doc.sel-1)*sizeof *a); doc.sel=doc.count-1;
        } else {
            memmove(doc.controls+1,doc.controls,doc.sel*sizeof *a); doc.sel=0;
        }
        *current()=tmp; changed(); break;
    }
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
    case RUN: if(hostFile>=0) { host_build(1); return; } if (debugging() || nbreak) debug_action(DBG_RESUME); else run_click(app); break;
    case STOP: if (debugging()) debug_action(DBG_END); else EnumWindows(stop_window,GetProcessId(child)); break;
    case REBUILD: if(hostFile>=0) host_build(0); else build_click(app); break;
    case THEME: theme_click(app); break;
    case RESET:
        toolbar=layoutBar=1; projectFold=0; showlog=0; zoomMode=100;
        for (int i=0;i<PANELS;i++) { hidden[i]=0; dock_panel(i,0); }
        arrange(); break;
    case SHORTCUTS: vc_message(frame,L"F5  Run     F7  Design / Code     F9  Breakpoint\nCtrl+F  Find     Ctrl+Space  Complete     Shift+F12  References\nCtrl+Shift+M  Fold     Ctrl+Shift+U  Expand all\nAlt+Enter  Project Properties     Ctrl+,  Settings\nF4  Properties     Ctrl+T  Toolbox     Ctrl+R  Project Explorer",L"VisualC shortcuts",MB_OK); break;
    case ABOUT: DialogBoxW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(104),frame,about_dialog); break;
    case OPTIONS: DialogBoxW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(103),frame,options_dialog); break;
    case UPDATES: check_updates(1); break;
    case GUIDE: ShellExecuteW(frame,L"open",L"https://github.com/Wimukthi/VisualC/tree/main/docs",NULL,NULL,SW_SHOWNORMAL); break;
    }
    redraw();
}
#include "icons.inc"
static const Action *lookup(int id) {
    for (int i=0;i<11;i++) for (const Action *a=menus[i].actions;a->id;a++) if (a->id==id) return a;
    return NULL;
}
static int menu_x(int index) {
    int x=38; for (int i=0;i<index;i++) x+=menus[i].width; return x;
}
static int menu_at(int x) {
    for (int i=0;i<11;i++) if (x>=menu_x(i) && x<menu_x(i+1)) return i;
    return -1;
}
static void popup(int index,int x,int y) {
    HMENU menu=CreatePopupMenu();
    HBRUSH brush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush};
    SetMenuInfo(menu,&info);
    for (const Action *a=menus[index].actions;a->id;a++) {
        if (a->id<0) AppendMenuW(menu,MF_SEPARATOR,0,NULL);
        else AppendMenuW(menu,MF_OWNERDRAW|(enabled(a->id)?0:MF_GRAYED),a->id,(PCWSTR)a);
    }
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,x,y,0,header,NULL);
    DestroyMenu(menu); DeleteObject(brush); menuHot=-1;
    if (id) command(id);
    InvalidateRect(header,NULL,FALSE);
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
        popup(12,pt.x,pt.y); return 0;
    }
    if(msg==WM_RBUTTONUP) {
        POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}; ClientToScreen(w,&pt);
        return SendMessageW(w,WM_CONTEXTMENU,(WPARAM)w,MAKELPARAM(pt.x,pt.y));
    }
    return CallWindowProcW(oldEditor,w,msg,wp,lp);
}
static void menu_open(int i) {
    POINT p={dip(menu_x(i)),dip(29)};
    ClientToScreen(header,&p); menuHot=i; InvalidateRect(header,NULL,FALSE); UpdateWindow(header);
    popup(i,p.x,p.y);
}
static int barX[96],barWidth[96];
static int bar_action(HDC dc,int pos) {
    int x=10;
    for (int i=0;i<(int)_countof(bar);i++) {
        int id=bar[i];
        if (id>=MARK && id<=PAUSEAPP && fullWidth<1120 && layoutBar) continue;
        int secondary=i>=(int)_countof(bar)-8;
        if (secondary?!layoutBar:!toolbar) continue;
        if (!id) { if (dc) box(dc,x+5,37,1,22,line); x+=12; continue; }
        int width=id==RUN?82:34;
        barX[id]=x; barWidth[id]=width;
        if (pos>=x && pos<x+width) return id;
        if (dc && RectVisible(dc,&(RECT){dip(x),dip(32),dip(x+width),dip(66)})) {
            if (barHot==id || checked(id)) box(dc,x,33,width-2,30,barHot==id?line:tile);
            flat(dc,x,33,32,30,id,enabled(id));
            if (id==RUN) label(dc,x+32,33,50,30,L"Start",ink,2);
        }
        x+=width;
    }
    return -1;
}
static void damage_chrome(HWND w,int m,int b) {
    if (m>=0) damage(w,menu_x(m),0,menus[m].width,30);
    if (b>0) damage(w,barX[b],32,barWidth[b],33);
}
static LRESULT CALLBACK chrome_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    switch(msg) {
    case WM_MEASUREITEM: {
        MEASUREITEMSTRUCT *m=(void *)lp;
        m->itemHeight=dip(29); m->itemWidth=dip(324); return TRUE;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *d=(void *)lp;
        const Action *a=(void *)d->itemData;
        HDC dc=d->hDC; int old=SaveDC(dc);
        SetViewportOrgEx(dc,d->rcItem.left,d->rcItem.top,NULL); SetBkMode(dc,TRANSPARENT);
        int width=logical(d->rcItem.right-d->rcItem.left);
        box(dc,0,0,width,29,(d->itemState&ODS_SELECTED)?tile:panel);
        COLORREF c=(d->itemState&ODS_DISABLED)?muted:ink;
        if (checked(a->id)) label(dc,0,0,32,29,L"✓",blue,3);
        else flat(dc,0,0,32,29,a->id,!(d->itemState&ODS_DISABLED));
        label(dc,36,0,width-(a->key&&*a->key?171:42),29,a->name,c,0);
        if (a->key) label(dc,width-136,0,134,29,a->key,muted,1);
        RestoreDC(dc,old); return TRUE;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps);
        HDC dc=begin_buffer(&chromeBuffer,target,ps.rcPaint);
        SetBkMode(dc,TRANSPARENT);
        box(dc,0,0,fullWidth,68,panel);
        if (ps.rcPaint.left<dip(36) && ps.rcPaint.top<dip(30)) {
            HICON mark=(HICON)SendMessageW(GetAncestor(w,GA_ROOT),WM_GETICON,ICON_BIG,0);
            if (mark) DrawIconEx(dc,dip(6),dip(1),mark,dip(28),dip(28),0,NULL,DI_NORMAL);
        }
        for (int i=0;i<11;i++) {
            if (menuHot==i) box(dc,menu_x(i),0,menus[i].width,30,tile);
            label(dc,menu_x(i),0,menus[i].width,30,menus[i].name,ink,1);
        }
        box(dc,0,29,fullWidth,1,line);
        if (toolbar || layoutBar) {
            bar_action(dc,-1);
            if (fullWidth>1390) label(dc,fullWidth-226,31,214,34,job?L"Building…":debugging()?L"Debugging":running()?L"Running":settings.optimize==1?L"Size    /    C17    /    x64":settings.optimize==2?L"No optimization   /   x64":L"Speed    /    C17    /    x64",muted,1);
            box(dc,0,66,fullWidth,1,line);
        }
        present_buffer(&chromeBuffer,dc,target,ps.rcPaint);
        EndPaint(w,&ps); return 0;
    }
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,w,0}; TrackMouseEvent(&track);
        int mh=y<30?menu_at(x):-1,bh=y>=30?bar_action(NULL,x):-1;
        if (mh!=menuHot || bh!=barHot) {
            damage_chrome(w,menuHot,barHot); damage_chrome(w,mh,bh);
            menuHot=mh; barHot=bh;
            if (bh>0) {
                const Action *action=lookup(bh);
                wchar_t text[140];
                swprintf_s(text,140,L"%s    %s",action->name,action->key?action->key:L"");
                note(text);
            }
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        if (barHot>0) note(job?L"Building…":running()?L"Running   •   Shift+F5 to stop":L"Ready    •    F1  Shortcuts    |    F7  Design / Code    |    F5  Run");
        damage_chrome(w,menuHot,barHot); menuHot=barHot=-1; return 0;
    case WM_LBUTTONDOWN:
        if (selectedProp>=0) commit(selectedProp);
        if (y<30) { int i=menu_at(x); if (i>=0) menu_open(i); }
        else { int id=bar_action(NULL,x); if (id>0) command(id); }
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
