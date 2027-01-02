/* Where the docked panels stand. A side of the workspace holds a stack of
   cells, and a cell holds one panel or several behind tabs. Every gap between
   them belongs to the main window and can be dragged. Zero means that a size
   was never chosen, so the panel takes its share of the room. */
enum { SIDE_LEFT, SIDE_RIGHT, SIDE_BOTTOM, SIDE_RIGHT_INNER, SIDE_LEFT_INNER, SIDES };
enum { GAP=5, TAB_STRIP=27, LOG_HEIGHT=176, BOTTOM_HEIGHT=190, CANVAS_WIDTH=240, CANVAS_HEIGHT=150 };
typedef struct { int side,cell,span; unsigned turn; } Dock;
typedef struct { int side,cell,x,y,w,h,count,front; } Cell;
typedef struct { int x,y,w,h,side,cell; } Splitter; /* No cell is the edge of the side. SIDES is Output. */
typedef struct { int side,cell,where; RECT r; } Drop; /* Before, after, on the cell, or 0 for a new one. */
enum { DROP_BEFORE=-1, DROP_NEW, DROP_AFTER, DROP_TAB };
static const Slot **panelSlot;
static Dock *docks;
static Cell *cells;
static Splitter *splitters;
static int cellCount,splitterCount,sideSize[SIDES],logHeight,workTop,workHeight,canvasLeft;
static int splitHot=-1,tabHot=-1,splitDrag=-1,tabDrag=-1,splitFrom,splitSize,splitNext,sizing;
static unsigned dockClock;
static HWND dropView;
static int moving=-1;
static void dock_panel(int id,int detach);
static int across(int side) { return side==SIDE_BOTTOM; }
static void default_docks(void) {
    static const int sides[]={SIDE_LEFT,SIDE_RIGHT,SIDE_RIGHT,SIDE_RIGHT},order[]={0,0,1,2};
    for(int i=0;i<PANELS;i++) docks[i]=(Dock){i<FIRST_PANE?sides[i]:SIDE_RIGHT_INNER,i<FIRST_PANE?order[i]:i-FIRST_PANE,0,0};
    memset(sideSize,0,sizeof sideSize); logHeight=0;
}
/* Code of a project without forms needs only the list of files. */
static int panel_shown(int i) {
    if(hidden[i] || floating[i]) return 0;
    if(closed) return i==PROJECT;
    return i>=FIRST_PANE || i==PROJECT || !((hostFile>=0 && view) || plain());
}
static int cell_of(int i) {
    for(int j=0;j<cellCount;j++) if(panel_shown(i) && !stowed[i] && cells[j].side==docks[i].side && cells[j].cell==docks[i].cell) return j;
    return -1;
}
/* A panel behind another tab, or stowed away on a small screen, is open but
   not on view. Asking for it brings it forward. */
static int panel_behind(int i) {
    int j=cell_of(i);
    return panel_shown(i) && (j<0 || cells[j].front!=i);
}
static void raise_panel(int i) { docks[i].turn=++dockClock; }
static int side_cells(int side,int *from) {
    int n=0; *from=0;
    for(int j=0;j<cellCount;j++) if(cells[j].side==side) { if(!n++) *from=j; }
    return n;
}
static void gather_cells(int height) {
    cellCount=0;
    for(int i=0;i<PANELS;i++) {
        stowed[i]=0; if(!panel_shown(i)) continue;
        const Dock *d=docks+i; int j=0;
        while(j<cellCount && (cells[j].side<d->side || (cells[j].side==d->side && cells[j].cell<d->cell))) j++;
        if(j<cellCount && cells[j].side==d->side && cells[j].cell==d->cell) {
            cells[j].count++; if(d->turn>docks[cells[j].front].turn) cells[j].front=i;
            continue;
        }
        memmove(cells+j+1,cells+j,(size_t)(cellCount-j)*sizeof *cells); cellCount++;
        cells[j]=(Cell){.side=d->side,.cell=d->cell,.count=1,.front=i};
    }
    /* A small screen has no room for a long stack. The panels used last stay. */
    for(int side=0;side<SIDES;side++) for(int from,n;(n=side_cells(side,&from))>max(1,across(side)?fullWidth/240:height/118);) {
        int out=from;
        for(int j=from;j<from+n;j++) if(docks[cells[j].front].turn<=docks[cells[out].front].turn) out=j;
        for(int i=0;i<PANELS;i++) if(panel_shown(i) && docks[i].side==side && docks[i].cell==cells[out].cell) stowed[i]=1;
        memmove(cells+out,cells+out+1,(size_t)(cellCount-out-1)*sizeof *cells); cellCount--;
    }
}
static int cell_holds(const Cell *c,int i) { return panel_shown(i) && !stowed[i] && docks[i].side==c->side && docks[i].cell==c->cell; }
/* Properties, or else the largest cell, takes up what a resized window adds. */
static void measure_side(int side,int from,int n,int room,int *length) {
    int fixed=0,loose=0,pick=from,least=min(80,room/n);
    for(int j=0;j<n;j++) {
        const Cell *c=cells+from+j; int want=docks[c->front].span;
        if(!want && !across(side)) want=c->front==PROJECT?clamp(room*28/100,133,300):c->front==LAYOUT?clamp(107+(room-510)/4,107,221):0;
        if(n==1) want=0;
        length[j]=want; fixed+=want; loose+=!want;
    }
    if(!loose) {
        for(int j=0;j<n;j++) { if(length[j]>length[pick-from]) pick=from+j; }
        for(int j=0;j<n;j++) if(cell_holds(cells+from+j,PROPERTIES)) pick=from+j;
        fixed-=length[pick-from]; length[pick-from]=0; loose=1;
    }
    /* Shrink the chosen sizes when they leave nothing for the others. */
    int space=room-loose*least;
    if(fixed>space) { int sum=0; for(int j=0;j<n;j++) if(length[j]) { length[j]=max(least,MulDiv(length[j],space,max(1,fixed))); sum+=length[j]; } fixed=sum; }
    for(int j=0,left=room-fixed;j<n;j++) if(!length[j]) { length[j]=max(least,left/loose); left-=length[j]; loose--; }
    int sum=0; for(int j=0;j<n;j++) sum+=length[j];
    for(int j=n;j-- && sum>room;) { int cut=min(sum-room,max(0,length[j]-least)); length[j]-=cut; sum-=cut; }
}
static void add_splitter(int x,int y,int w,int h,int side,int cell) { splitters[splitterCount++]=(Splitter){x,y,w,h,side,cell}; }
static void lay_side(int side,int x,int y,int w,int h) {
    static int *length; int from,n=side_cells(side,&from);
    if(!n) return;
    if(!length) length=shell_memory(PANELS,sizeof *length);
    int flat_=across(side);
    measure_side(side,from,n,(flat_?w:h)-(n-1)*GAP,length);
    for(int j=0,at=flat_?x:y;j<n;j++) {
        Cell *c=cells+from+j;
        c->x=flat_?at:x; c->y=flat_?y:at; c->w=flat_?length[j]:w; c->h=flat_?h:length[j];
        at+=length[j];
        if(j<n-1) { if(flat_) add_splitter(at,y,GAP,h,side,from+j); else add_splitter(x,at,w,GAP,side,from+j); }
        at+=GAP;
        for(int i=0;i<PANELS;i++) if(cell_holds(c,i)) place(pane[i],c->x,c->y,c->w,c->h-(c->count>1?TAB_STRIP:0),c->front==i);
    }
}
/* Divide the room between the toolbars and the status line. What the panels
   leave over belongs to the designer and the code. */
static void lay_panels(int top,int height,int *bottom) {
    int size[SIDES]={0},from,usual[SIDES]={0},total=CANVAS_WIDTH; static const int order[]={SIDE_RIGHT_INNER,SIDE_LEFT_INNER,SIDE_RIGHT,SIDE_LEFT};
    workTop=top; workHeight=height; splitterCount=0;
    gather_cells(height);
    for(int i=0;i<PANELS;i++) {
        if(floating[i] || hidden[i]) ShowWindow(pane[i],hidden[i] || (closed && i!=PROJECT) || (i<FIRST_PANE && i!=PROJECT && ((hostFile>=0 && view) || plain()))?SW_HIDE:SW_SHOWNA);
        else if(cell_of(i)<0) place(pane[i],0,0,0,0,0);
        else usual[docks[i].side]=max(usual[docks[i].side],across(docks[i].side)?BOTTOM_HEIGHT:panelSlot[i]->w);
    }
    for(int s=0;s<SIDES;s++) if(side_cells(s,&from)) { size[s]=sideSize[s]?sideSize[s]:usual[s]; if(!across(s)) total+=size[s]+GAP; }
    for(int i=0;i<4 && total>fullWidth;i++) { int s=order[i],cut=min(total-fullWidth,max(0,size[s]-120)); size[s]-=cut; total-=cut; }
    int left=0,right=fullWidth;
    if(size[SIDE_LEFT]) { lay_side(SIDE_LEFT,0,top,size[SIDE_LEFT],height); left=size[SIDE_LEFT]; add_splitter(left,top,GAP,height,SIDE_LEFT,-1); left+=GAP; }
    if(size[SIDE_LEFT_INNER]) { lay_side(SIDE_LEFT_INNER,left,top,size[SIDE_LEFT_INNER],height); left+=size[SIDE_LEFT_INNER]; add_splitter(left,top,GAP,height,SIDE_LEFT_INNER,-1); left+=GAP; }
    if(size[SIDE_RIGHT]) { right-=size[SIDE_RIGHT]; lay_side(SIDE_RIGHT,right,top,size[SIDE_RIGHT],height); right-=GAP; add_splitter(right,top,GAP,height,SIDE_RIGHT,-1); }
    if(size[SIDE_RIGHT_INNER]) { right-=size[SIDE_RIGHT_INNER]; lay_side(SIDE_RIGHT_INNER,right,top,size[SIDE_RIGHT_INNER],height); right-=GAP; add_splitter(right,top,GAP,height,SIDE_RIGHT_INNER,-1); }
    canvasLeft=left; cw=max(1,right-left); ch=height;
    if(size[SIDE_BOTTOM]) {
        int h=clamp(size[SIDE_BOTTOM],80,max(80,height-CANVAS_HEIGHT-(showlog?80+GAP:0)-GAP)); ch-=h+GAP;
        lay_side(SIDE_BOTTOM,left,top+height-h,cw,h); add_splitter(left,top+ch,cw,GAP,SIDE_BOTTOM,-1);
    }
    *bottom=0;
    if(showlog) { *bottom=clamp(logHeight?logHeight:LOG_HEIGHT,80,max(80,ch-CANVAS_HEIGHT-GAP)); ch-=*bottom+GAP; add_splitter(left,top+ch,cw,GAP,SIDES,-1); }
    ch=max(1,ch);
}
/* The tabs below a cell. They stand in the order of the panels. */
static int tab_rect(const Cell *c,int which,RECT *r) {
    int n=0; if(c->count<2) return 0;
    for(int i=0;i<PANELS;i++) if(cell_holds(c,i)) {
        if(i==which) { int w=min(c->w/c->count,136); *r=(RECT){c->x+n*w,c->y+c->h-TAB_STRIP,c->x+(n+1)*w,c->y+c->h}; return 1; }
        n++;
    }
    return 0;
}
static int tab_under(int x,int y) {
    RECT r; POINT p={x,y};
    for(int j=0;j<cellCount;j++) for(int i=0;i<PANELS;i++) if(cell_holds(cells+j,i) && tab_rect(cells+j,i,&r) && PtInRect(&r,p)) return i;
    return -1;
}
static int splitter_under(int x,int y) {
    for(int i=0;i<splitterCount;i++) { const Splitter *s=splitters+i; if(x>=s->x && x<s->x+s->w && y>=s->y && y<s->y+s->h) return i; }
    return -1;
}
static COLORREF output_shade(void) { return blue==ink?back:blend(ink,back,6); }
/* The title of the Output panel. Parts: 1 the text, 2 Show log, 3 Clear, 4 close. */
static int running(void);
static int log_part(int x,int y) {
    int right=canvasLeft+cw;
    if(!showlog || x<canvasLeft || x>=right || y<workTop+ch+GAP || y>=workTop+ch+GAP+LOG_HEAD) return 0;
    return x>=right-27?4:x>=right-83?3:!logShown && x>=right-180?2:1;
}
static int logHot;
static void paint_log_title(HDC dc) {
    int y=workTop+ch+GAP,right=canvasLeft+cw; if(!showlog) return;
    PCWSTR state=job?L"Building…":debugging()?session.paused?L"Paused in the debugger":L"Running in the debugger":running()?L"The program is running":L"";
    box(dc,canvasLeft,y,cw,LOG_HEAD,tile); box(dc,canvasLeft,y,3,LOG_HEAD,blue);
    label(dc,canvasLeft+12,y,150,LOG_HEAD,logShown?L"Output":listed==-2?L"Output  •  Matches":referencePage>=0?L"Output  •  References":L"Output  •  Problems",ink,2);
    label(dc,canvasLeft+166,y,max(1,cw-166-190),LOG_HEAD,state,muted,0);
    if(logHot>1) box(dc,logHot==4?right-27:logHot==3?right-83:right-180,y+2,logHot==4?25:logHot==3?55:96,LOG_HEAD-4,line);
    if(!logShown) label(dc,right-180,y,96,LOG_HEAD,L"Show the log",blue,1);
    label(dc,right-83,y,55,LOG_HEAD,L"Clear",job?muted:blue,1); label(dc,right-27,y,26,LOG_HEAD,L"×",ink,1);
}
static void output_menu(int x,int y);
static COLORREF shade(int part) { return blue==ink?panel:blend(ink,panel,part); }
void ide_paint(HDC dc) {
    if(!splitters || !scale) return;
    SetBkMode(dc,TRANSPARENT); paint_log_title(dc);
    for(int i=0;i<splitterCount;i++) { const Splitter *s=splitters+i; box(dc,s->x,s->y,s->w,s->h,i==splitHot || i==splitDrag?blue:shade(13)); }
    for(int j=0;j<cellCount;j++) {
        const Cell *c=cells+j; RECT r; if(c->count<2) continue;
        box(dc,c->x,c->y+c->h-TAB_STRIP,c->w,TAB_STRIP,shade(13));
        for(int i=0;i<PANELS;i++) if(cell_holds(c,i) && tab_rect(c,i,&r)) {
            int front=c->front==i,w=r.right-r.left;
            if(front || i==tabHot) box(dc,r.left,r.top,w,TAB_STRIP,front?panel:tile);
            if(front) box(dc,r.left,r.bottom-2,w,2,blue);
            label(dc,r.left+4,r.top,w-8,TAB_STRIP-2,panelSlot[i]->text,front?ink:muted,1);
        }
    }
}
static void damage_frame(void) { InvalidateRect(frame,NULL,FALSE); }
/* Sizes on the screen become the chosen sizes once one of them is dragged. */
static void keep_spans(int side) {
    for(int j=0;j<cellCount;j++) if(cells[j].side==side)
        for(int i=0;i<PANELS;i++) if(docks[i].side==side && docks[i].cell==cells[j].cell) docks[i].span=across(side)?cells[j].w:cells[j].h;
}
static void set_span(const Cell *c,int span) { for(int i=0;i<PANELS;i++) if(docks[i].side==c->side && docks[i].cell==c->cell) docks[i].span=span; }
static int vertical_bar(const Splitter *s) { return s->w==GAP && s->h!=GAP; }
static void begin_split(int i,int x,int y) {
    const Splitter *s=splitters+i; splitDrag=i; splitFrom=vertical_bar(s)?x:y;
    if(s->cell>=0) { keep_spans(s->side); splitSize=docks[cells[s->cell].front].span; splitNext=docks[cells[s->cell+1].front].span; }
    else if(s->side==SIDES) { RECT r; GetWindowRect(output,&r); splitSize=logical(r.bottom-r.top)+LOG_HEAD; splitNext=ch; }
    else { int from; side_cells(s->side,&from); splitSize=across(s->side)?cells[from].h:cells[from].w; splitNext=across(s->side)?ch:cw; }
    SetCapture(frame); damage_frame();
}
static void move_split(int x,int y) {
    Splitter s=splitters[splitDrag]; int d=(vertical_bar(&s)?x:y)-splitFrom;
    if(s.cell>=0) {
        d=clamp(d,min(0,80-splitSize),max(0,splitNext-80));
        set_span(cells+s.cell,splitSize+d); set_span(cells+s.cell+1,splitNext-d);
    } else {
        int *size=s.side==SIDES?&logHeight:sideSize+s.side,flat_=s.side==SIDES || across(s.side);
        if(s.side!=SIDE_LEFT && s.side!=SIDE_LEFT_INNER) d=-d;
        *size=clamp(splitSize+d,min(splitSize,flat_?80:120),max(splitSize,splitSize+splitNext-(flat_?CANVAS_HEIGHT:CANVAS_WIDTH)));
    }
    arrange();
}
static void reset_split(int i) {
    Splitter s=splitters[i];
    if(s.cell>=0) { for(int p=0;p<PANELS;p++) if(docks[p].side==s.side) docks[p].span=0; }
    else if(s.side==SIDES) logHeight=0; else sideSize[s.side]=0;
    arrange();
}
/* Where a panel would land if it were dropped here. */
static int drop_target(int x,int y,Drop *d) {
    for(int j=0;j<cellCount;j++) {
        const Cell *c=cells+j;
        if(x<c->x || y<c->y || x>=c->x+c->w || y>=c->y+c->h) continue;
        int at=across(c->side)?(x-c->x)*100/max(1,c->w):(y-c->y)*100/max(1,c->h);
        *d=(Drop){c->side,c->cell,at<30?DROP_BEFORE:at>70?DROP_AFTER:DROP_TAB,{c->x,c->y,c->x+c->w,c->y+c->h}};
        if(d->where!=DROP_TAB) {
            if(across(c->side)) { if(d->where<0) d->r.right=c->x+c->w/2; else d->r.left=c->x+c->w/2; }
            else if(d->where<0) d->r.bottom=c->y+c->h/2; else d->r.top=c->y+c->h/2;
        }
        return 1;
    }
    if(x<0 || x>=fullWidth || y<workTop || y>=workTop+workHeight) return 0;
    int from,right=canvasLeft+cw,w=min(294,cw/3);
    if(x<canvasLeft+min(150,cw/4)) {
        int outer=!side_cells(SIDE_LEFT,&from);
        *d=(Drop){outer?SIDE_LEFT:SIDE_LEFT_INNER,0,DROP_NEW,{outer?0:canvasLeft,workTop,(outer?0:canvasLeft)+w,workTop+workHeight}};
    } else if(x>=right-min(150,cw/4)) {
        int outer=!side_cells(SIDE_RIGHT,&from),edge=outer?fullWidth:right;
        *d=(Drop){outer?SIDE_RIGHT:SIDE_RIGHT_INNER,0,DROP_NEW,{edge-w,workTop,edge,workTop+workHeight}};
    } else if(y>=workTop+workHeight*3/4) *d=(Drop){SIDE_BOTTOM,0,DROP_NEW,{canvasLeft,workTop+workHeight-BOTTOM_HEIGHT,right,workTop+workHeight}};
    else return 0;
    return 1;
}
static void drop_panel(int id,const Drop *d) {
    Dock *me=docks+id; int last=-1,span=0;
    me->side=-1;
    for(int i=0;i<PANELS;i++) if(docks[i].side==d->side) { last=max(last,docks[i].cell); if(docks[i].cell==d->cell) span=docks[i].span; }
    me->span=0;
    if(d->where==DROP_TAB) { me->cell=d->cell; me->span=span; }
    else if(d->where==DROP_NEW) { me->cell=last+1; for(int i=0;i<PANELS;i++) if(docks[i].side==d->side) docks[i].span=0; }
    else {
        /* The new cell shares the room of the one it was dropped on. */
        me->cell=d->cell+(d->where==DROP_AFTER);
        for(int i=0;i<PANELS;i++) if(docks[i].side==d->side) {
            if(docks[i].cell==d->cell && span) docks[i].span=me->span=max(80,span/2);
            if(docks[i].cell>=me->cell) docks[i].cell++;
        }
    }
    me->side=d->side; raise_panel(id);
    if(floating[id]) dock_panel(id,0); else arrange();
}
static void show_drop(const Drop *d) {
    if(!d) { if(dropView) ShowWindow(dropView,SW_HIDE); return; }
    if(!dropView) {
        WNDCLASSW cls={0};
        cls.lpfnWndProc=DefWindowProcW; cls.hInstance=GetModuleHandleW(NULL); cls.lpszClassName=L"VCDropView"; cls.hbrBackground=CreateSolidBrush(RGB(58,132,232));
        RegisterClassW(&cls);
        dropView=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"",WS_POPUP,0,0,1,1,frame,NULL,cls.hInstance,NULL);
        if(!dropView) return;
        SetLayeredWindowAttributes(dropView,0,96,LWA_ALPHA);
    }
    POINT p={dip(d->r.left),dip(d->r.top)}; ClientToScreen(frame,&p);
    SetWindowPos(dropView,HWND_TOP,p.x,p.y,dip(d->r.right)-dip(d->r.left),dip(d->r.bottom)-dip(d->r.top),SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
static int drop_under(Drop *d) {
    POINT p; GetCursorPos(&p); ScreenToClient(frame,&p);
    return GetKeyState(VK_CONTROL)>=0 && drop_target(logical(p.x),logical(p.y),d);
}
static void frame_cursor(int i) { SetCursor(LoadCursorW(NULL,i<0?IDC_ARROW:vertical_bar(splitters+i)?IDC_SIZEWE:IDC_SIZENS)); }
/* The gaps and the tabs are the only visible parts of the main window. */
static void title_menu(int id,POINT p);
static int layout_message(UINT msg,WPARAM wp,LPARAM lp) {
    int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    static POINT origin;
    if(!splitters) return 0;
    switch(msg) {
    case WM_ENTERSIZEMOVE: sizing=1; return 0;
    case WM_EXITSIZEMOVE: sizing=0; return 0;
    case WM_SETCURSOR: {
        POINT p; if((HWND)wp!=frame || LOWORD(lp)!=HTCLIENT) return 0;
        GetCursorPos(&p); ScreenToClient(frame,&p); frame_cursor(splitDrag>=0?splitDrag:splitter_under(logical(p.x),logical(p.y))); return 1;
    }
    case WM_LBUTTONDBLCLK: case WM_LBUTTONDOWN: {
        int s=splitter_under(x,y),t=s<0?tab_under(x,y):-1;
        if(s>=0) { if(msg==WM_LBUTTONDBLCLK) reset_split(s); else begin_split(s,x,y); return 1; }
        int part=s<0 && t<0?log_part(x,y):0;
        if(part==2) log_show(); else if(part==3 && !job) log_clear(); else if(part==4) { showlog=0; arrange(); }
        if(t<0) return part>0;
        if(msg==WM_LBUTTONDBLCLK) { dock_panel(t,1); return 1; }
        raise_panel(t); arrange(); SetFocus(pane[t]);
        tabDrag=t; origin=(POINT){x,y}; SetCapture(frame); return 1;
    }
    case WM_RBUTTONUP: {
        int t=tab_under(x,y); POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}; 
        ClientToScreen(frame,&p); if(t>=0) title_menu(t,p); else if(log_part(x,y)) output_menu(p.x,p.y); else return 0;
        return 1;
    }
    case WM_MOUSEMOVE: {
        if(splitDrag>=0) { move_split(x,y); return 1; }
        if(tabDrag>=0) {
            if(abs(x-origin.x)>5 || abs(y-origin.y)>5) {
                int id=tabDrag; tabDrag=-1; dock_panel(id,1); SetCapture(pane[id]); moving=id;
            }
            return 1;
        }
        int s=splitter_under(x,y),t=s<0?tab_under(x,y):-1;
        int part=s<0 && t<0?log_part(x,y):0;
        if(s!=splitHot || t!=tabHot || part!=logHot) { splitHot=s; tabHot=t; logHot=part; damage_frame(); }
        TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,frame,0}; TrackMouseEvent(&track); return 1;
    }
    case WM_MOUSELEAVE: if(splitHot>=0 || tabHot>=0 || logHot) { splitHot=tabHot=-1; logHot=0; damage_frame(); } return 1;
    case WM_LBUTTONUP: if(splitDrag<0 && tabDrag<0) return 0;
        ReleaseCapture(); return 1;
    case WM_CAPTURECHANGED: if(splitDrag>=0) damage_frame(); splitDrag=tabDrag=-1; return 0;
    }
    return 0;
}
/* Every choice is a line of its own, so versions can add and remove them.
   Panels of the source project go by their file number. */
static int nameWidth,helpHeight,toolShare;
static void save_bars(FILE *);
static void read_bar(int,char *);
static int pane_identity(int i) { return i<FIRST_PANE?-1-i:extraPane[i-FIRST_PANE]->identity; }
static PCWSTR panelFile=L"build\\panels.ini";
static void panel_settings(int save) {
    char line[2400]; FILE *f=_wfopen(panelFile,save?L"w":L"r");
    if(!f) return;
    if(save) {
        for(int s=0;s<SIDES;s++) fprintf(f,"side %d %d\n",s,sideSize[s]);
        fprintf(f,"output %d\nnames %d\nhelp %d\ntools %d\n",logHeight,nameWidth,helpHeight,toolShare);
        for(int i=0;i<PANELS;i++) fprintf(f,"panel %d %d %d %d %u\n",pane_identity(i),docks[i].side,docks[i].cell,docks[i].span,docks[i].turn);
        save_bars(f);
    } else while(fgets(line,sizeof line,f)) {
        int a,b,c,d; unsigned e;
        if(sscanf(line,"side %d %d",&a,&b)==2 && a>=0 && a<SIDES && b>=0 && b<4000) sideSize[a]=b;
        else if(sscanf(line,"output %d",&a)==1) logHeight=clamp(a,0,4000);
        else if(sscanf(line,"names %d",&a)==1) nameWidth=clamp(a,0,1000);
        else if(sscanf(line,"help %d",&a)==1) helpHeight=clamp(a,0,1000);
        else if(sscanf(line,"tools %d",&a)==1) toolShare=clamp(a,0,100);
        else if(sscanf(line,"panel %d %d %d %d %u",&a,&b,&c,&d,&e)==5) {
            for(int i=0;i<PANELS;i++) if(pane_identity(i)==a && b>=0 && b<SIDES && c>=0 && c<1000 && d>=0 && d<4000) {
                docks[i]=(Dock){b,c,d,e}; if(e<UINT_MAX/2) dockClock=max(dockClock,e);
            }
        } else if(sscanf(line,"bar %d",&a)==1) read_bar(a,strchr(line+4,' '));
    }
    fclose(f);
}
