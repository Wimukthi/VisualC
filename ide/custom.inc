/* Runtime side of the form compiler. The generated arrays are immutable.
   Assign compact indexes to panes and strips once, then dispatch a custom
   command by direct ID lookup. No design file is opened on the hot path. */
static int *collapsed,priorityPane=-1;
static int enabled(int id);
static int extension_checked(const ExtSpec *e) {
    if(e->kind==EXT_PANE) return !hidden[FIRST_PANE+e->index] && !collapsed[e->index];
    if(e->kind==EXT_BAR) return !barHidden[e->index];
    return 0;
}
static void invoke_extension(const ExtSpec *e) {
    if(e->kind==EXT_PANE) {
        priorityPane=e->index;
        toggle_panel(FIRST_PANE+e->index,collapsed[e->index]);
        return;
    }
    if(e->kind==EXT_BAR) {
        barHidden[e->index]=!barHidden[e->index];
        arrange(); InvalidateRect(header,NULL,FALSE); return;
    }
    if(e->kind!=EXT_COMMAND) return;
    /* A command is a bounded, ordered sequence. The compiler disallows
       nested sequences. Recheck availability after each state transition,
       and stop when an action starts an asynchronous build or closes us. */
    for(int j=0;j<e->count;j++) {
        const ExtItem *step=e->fields+j;
        if(!step->action) { note(step->box.text); continue; }
        if(!enabled(step->action)) { note(L"Command stopped. The next action is unavailable."); return; }
        command(step->action);
        if(!IsWindow(frame) || job || step->action==QUIT) return;
    }
    designer_handler((int)(e-builtExtensions));
}

/* Cache the packed geometry on layout changes. Each action has a chain
   of its visible copies so hover invalidation touches only those buttons.
   Space is proportional to the compiled button count, never the limit. */
typedef struct { int x,width,strip,next; const Action *action; } StripButton;
static StripButton *stripButtons;
/* Window IDs are for notifications. Retain actual handles so rescaling a
   large pane never has to search its children once for every control. */
static HWND **fieldHandles;
static int *stripHead,*stripLeft,*stripRight,*stripTop,*stripTitle,*stripBegin,*stripEnd;

/* Allocate mutable runtime tables once from actual generated counts. The
   compiled descriptors themselves live in read-only, shareable PE pages. */
static void connect_extensions(void) {
#define TABLE(p,n) p=shell_memory((n),sizeof *p)
    TABLE(fieldHandles,surfaceCount);
    TABLE(pane,PANELS); TABLE(paneSpec,PANELS); TABLE(hidden,PANELS); TABLE(floating,PANELS);
    TABLE(panelBuffer,PANELS);
    TABLE(extraPane,customPaneCount); TABLE(collapsed,customPaneCount);
    TABLE(extraBar,customBarCount); TABLE(barHidden,customBarCount);
    TABLE(stripButtons,(size_t)customButtonCount+1);
    TABLE(stripHead,EXT_BASE+surfaceCount); TABLE(stripLeft,customBarCount);
    TABLE(stripRight,customBarCount); TABLE(stripTop,customBarCount);
    TABLE(stripTitle,customBarCount); TABLE(stripBegin,customBarCount); TABLE(stripEnd,customBarCount);
#undef TABLE
    for(int i=0;i<surfaceCount;i++) {
        const ExtSpec *e=builtExtensions+i;
        if(e->kind==EXT_PANE) {
            if(e->role<0) extraPane[e->index]=e;
            int index=e->role<0?FIRST_PANE+e->index:e->role;
            if(index>=PANELS) ExitProcess(ERROR_INVALID_DATA);
            paneSpec[index]=e;
        }
        if(e->kind==EXT_BAR) extraBar[e->index]=e;
        if(e->kind==EXT_EDITOR) editorSpec=e;
        if(e->kind==EXT_ROOT) rootSpec=e;
    }
    for(int i=0;i<PANELS;i++) if(!paneSpec[i]) ExitProcess(ERROR_INVALID_DATA);
    if(!rootSpec || !editorSpec) ExitProcess(ERROR_INVALID_DATA);
}
static int overflowTop=-1;
static int strip_space(void) {
    if(!customBarCount) return 0;
    memset(stripHead,0,(EXT_BASE+surfaceCount)*sizeof *stripHead);
    int y=toolbar || layoutBar?67:30;
    int start=y,x=0,used=0,limit=max(1,fullWidth-36);
    int maxRows=max(1,(fullHeight-540)/34);
    overflowTop=-1;
    int primaryX=10;
    for(int i=0;i<customBarCount;i++) {
        stripTop[i]=-1;
        const ExtSpec *e=extraBar[i];
        /* Both native strips use the first row, with the same geometry
           cache, action lookup, clipping and invalidation as new strips. */
        int primary=e->role>=0;
        if(primary?(e->role? !layoutBar:!toolbar):barHidden[i]) continue;
        int needed=stripTitle[i]+10;
        for(const Action *a=e->actions;a->id;a++) needed+=a->id<0?12:max(32,a->w);
        if(!primary && x && x+needed>limit) {
            if(y+34>=start+34*maxRows) {
                stripTop[i]=-2; overflowTop=y; continue;
            }
            y+=34; x=0;
        }
        int pos=primary?primaryX:x;
        stripLeft[i]=pos; stripTop[i]=primary?31:y; pos+=stripTitle[i];
        stripBegin[i]=used;
        for(const Action *a=e->actions;a->id;a++) {
            int width=a->id<0?12:max(32,a->w);
            if(primary && a->id>=MARK && a->id<=PAUSEAPP && fullWidth<1120 && layoutBar) continue;
            if(pos+width>(primary?fullWidth:limit)) break;
            int n=++used;
            stripButtons[n]=(StripButton){pos,width,i,a->id>0?stripHead[a->id]:0,a};
            if(a->id>0) stripHead[a->id]=n;
            pos+=width;
        }
        stripEnd[i]=used;
        if(primary) stripRight[i]=primaryX=pos;
        else stripRight[i]=x=pos+10;
    }
    return x?y+34-start:0;
}
static int custom_strip(HDC dc,int mx,int my,int *open) {
    if(overflowTop>=0) {
        if(dc) label(dc,fullWidth-36,overflowTop,36,33,L"»",blue,3);
        else if(mx>=fullWidth-36 && my>=overflowTop && my<overflowTop+34) {
            if(open) *open=customBarCount;
            return -1;
        }
    }
    for(int i=0;i<customBarCount;i++) {
        int top=stripTop[i],left=stripLeft[i],right=stripRight[i];
        if(top<0 || (!dc && (my<top || my>=top+34 || mx<left || mx>=right))) continue;
        int x=left+stripTitle[i];
        if(dc) {
            if(!RectVisible(dc,&(RECT){dip(left),dip(top),dip(right),dip(top+34)})) continue;
            if(stripTitle[i]) label(dc,left+10,top,stripTitle[i]-32,33,extraBar[i]->box.text,muted,2);
            if(stripTitle[i]) label(dc,x-23,top,20,33,L"▾",blue,1);
            if(stripTitle[i]) box(dc,left,top+33,right-left,1,line);
        } else if(mx<x) { if(open) *open=i; return -1; }
        for(int j=stripBegin[i]+1;j<=stripEnd[i];j++) {
            const StripButton *b=stripButtons+j;
            const Action *a=b->action;
            int width=b->width;
            x=b->x;
            if(!dc) {
                if(mx>=x && mx<x+width) return a->id;
            } else if(a->id<0) box(dc,x+5,top+6,1,22,line);
            else if(RectVisible(dc,&(RECT){dip(x),dip(top),dip(x+width),dip(top+33)})) {
                if(barHot==a->id || checked(a->id)) box(dc,x,top+2,width-2,30,barHot==a->id?line:tile);
                flat(dc,x,top+2,32,30,a->id,enabled(a->id));
                if(width>38) label(dc,x+32,top,width-34,33,a->name,ink,0);
            }
        }
        if(!dc) return -1;
    }
    return -1;
}

/* A custom dock uses real child windows. Keep the same HWNDs and text
   when floated. The 28 DIP title is outside the designed client area. */
enum { FIELD_BASE=1600 };
static void pane_fields(HWND w,const ExtSpec *e) {
    if(!e->count) return;
    HWND *handles=fieldHandles[e-builtExtensions]=shell_memory(e->count,sizeof *handles);
    static const PCWSTR classes[]={L"BUTTON",L"STATIC",L"EDIT",L"BUTTON",L"BUTTON",L"COMBOBOX",L"LISTBOX",L"EDIT"};
    static const DWORD styles[]={BS_OWNERDRAW|WS_TABSTOP,SS_CENTERIMAGE|SS_NOPREFIX,
        WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,BS_AUTOCHECKBOX|WS_TABSTOP,BS_AUTORADIOBUTTON|WS_TABSTOP,
        CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,WS_BORDER|WS_VSCROLL|WS_TABSTOP|LBS_NOINTEGRALHEIGHT,
        WS_BORDER|ES_MULTILINE|WS_VSCROLL|WS_TABSTOP|ES_AUTOVSCROLL};
    for(int j=0;j<e->count;j++) {
        const ExtItem *a=e->fields+j;
        int k=a->tool;
        HWND c=CreateWindowExW(0,classes[k],a->box.text,WS_CHILD|styles[k],0,0,1,1,w,
            (HMENU)(INT_PTR)(FIELD_BASE+j),GetModuleHandleW(NULL),NULL);
        handles[j]=c;
        if(!c) { note(L"Windows could not create a designer control."); continue; }
        if(k==5 || k==6) {
            wchar_t values[220],*ctx;
            wcsncpy_s(values,220,a->box.text,_TRUNCATE);
            for(wchar_t *v=wcstok_s(values,L"|",&ctx);v;v=wcstok_s(NULL,L"|",&ctx))
                SendMessageW(c,k==5?CB_ADDSTRING:LB_ADDSTRING,0,(LPARAM)v);
            SendMessageW(c,k==5?CB_SETCURSEL:LB_SETCURSEL,0,0);
        }
    }
}
static void resize_fields(const ExtSpec *e,int width,int height) {
    HWND *handles=fieldHandles[e-builtExtensions];
    if(!handles) return; /* Early WM_SIZE during creation. */
    int inset=e->role<0?28:0;
    int dx=width-e->box.w,dy=height-inset-e->box.h;
    for(int j=0;j<e->count;j++) {
        const ExtItem *a=e->fields+j;
        const Slot *s=&a->box;
        if(handles[j]) place(handles[j],s->x,inset+max(0,s->y+((a->anchor&4)?dy:0)),
            max(8,s->w+((a->anchor&1)?dx:0)),a->tool==5?200:max(8,s->h+((a->anchor&2)?dy:0)),1);
    }
}
/* A native pane can mix specialized rendering and ordinary widgets.
   Match notifications by full window ID, not the 16-bit WM_COMMAND copy. */
static int designer_notify(const ExtSpec *e,WPARAM wp,LPARAM lp) {
    if(!e || !e->count || !lp || HIWORD(wp)!=BN_CLICKED) return 0;
    int j=GetDlgCtrlID((HWND)lp)-FIELD_BASE;
    if(j<0 || j>=e->count || !e->fields[j].action) return 0;
    command(e->fields[j].action);
    return 1;
}
static int dialog_notify(int role,WPARAM wp,LPARAM lp) {
    if(!lp || HIWORD(wp)!=BN_CLICKED) return 0;
    int id=GetDlgCtrlID((HWND)lp);
    if(id<1000) return 0;
    for(int i=0;i<surfaceCount;i++) {
        const ExtSpec *e=builtExtensions+i;
        if(e->kind!=EXT_DIALOG || e->role!=role) continue;
        for(int j=0;j<e->count;j++) {
            const ExtItem *a=e->fields+j;
            if(a->controlId==id && a->action) { command(a->action); return 1; }
        }
    }
    return 0;
}
/* Stack added windows alongside the workspace. Hidden and floating panes
   reclaim their allocation. Preserve an editing area on compact screens. */
static int arrange_extensions(int right,int left,int top,int height) {
    /* When the stack cannot fit another usable title and button, leave
       excess windows in Window. Picking one promotes it without changing
       saved hidden flags. Resizing larger restores the whole stack. */
    int count=0,width=0,capacity=max(1,height/118);
    int first=priorityPane>=0?priorityPane:0;
    for(int n=0;n<customPaneCount;n++) {
        int j=first+n;
        if(j>=customPaneCount) j-=customPaneCount;
        int i=FIRST_PANE+j;
        collapsed[j]=0;
        if(hidden[i] || floating[i]) continue;
        if(count>=capacity) {
            collapsed[j]=1;
            place(pane[i],0,0,0,0,0);
            continue;
        }
        count++; width=max(width,extraPane[j]->box.w);
    }
    if(!count) return 0;
    width=min(width,max(120,fullWidth-left-right-240));
    int y=top;
    for(int i=FIRST_PANE;i<PANELS;i++) if(!hidden[i] && !floating[i] && !collapsed[i-FIRST_PANE]) {
        int h=(top+height-y)/count--;
        place(pane[i],fullWidth-right-width-3,y,width,h-3,1);
        y+=h;
    }
    return width+3;
}
