/* What the workspace shows while no project is open. */
static wchar_t startList[RECENTS][MAX_PATH];
static int startCount,startHot=-1;
static void recent_open(PCWSTR);
enum { START_NEW, START_OPEN, START_LEARN, START_RECENT };
static RECT start_rect(int i) {
    int w=min(560,cw-40),x=(cw-w)/2,top=max(24,(ch-470)/3);
    if(i<START_RECENT) { int each=(w-24)/3; return (RECT){x+i*(each+12),top+92,x+i*(each+12)+each,top+164}; }
    int y=top+222+(i-START_RECENT)*46; return (RECT){x,y,x+w,y+42};
}
static int start_at(int x,int y) {
    POINT p={x,y}; for(int i=0;i<START_RECENT+startCount;i++) { RECT r=start_rect(i); if(PtInRect(&r,p)) return i; }
    return -1;
}
static void draw_start(HDC dc) {
    static const struct { PCWSTR name; int icon; } big[]={{L"New Project…",NEW},{L"Open Project…",OPEN},{L"Learn C…",LESSONS}};
    RECT r=start_rect(START_NEW); int x=r.left,w=min(560,cw-40);
    box(dc,0,0,cw,ch,back);
    label(dc,x,r.top-88,w,34,L"No project is open",ink,2);
    label(dc,x,r.top-56,w,28,L"Start something new or go on with your last project.",muted,0);
    for(int i=0;i<START_RECENT;i++) {
        r=start_rect(i); int tall=r.bottom-r.top,wide=r.right-r.left;
        box(dc,r.left,r.top,wide,tall,startHot==i?tile:panel); outline(dc,r.left,r.top,wide,tall,startHot==i?blue:line);
        flat(dc,r.left,r.top+8,wide,30,big[i].icon,1); label(dc,r.left+4,r.top+38,wide-8,28,big[i].name,ink,1);
    }
    if(!startCount) return;
    r=start_rect(START_RECENT); label(dc,x,r.top-34,w,28,L"Recent projects",blue,2);
    for(int i=0;i<startCount;i++) {
        r=start_rect(START_RECENT+i); if(r.bottom>ch) break;
        if(startHot==START_RECENT+i) { box(dc,r.left,r.top,w,42,tile); box(dc,r.left,r.top,3,42,blue); }
        PCWSTR name=wcsrchr(startList[i],L'\\'); wchar_t stem[MAX_PATH]; wcscpy(stem,name?name+1:startList[i]); wchar_t *dot=wcsrchr(stem,L'.'); if(dot) *dot=0;
        label(dc,r.left+12,r.top+1,w-20,21,stem,ink,0); label(dc,r.left+12,r.top+20,w-20,19,startList[i],muted,0);
    }
}
static void start_hover(int x,int y) {
    int at=start_at(x,y); SetCursor(LoadCursorW(NULL,at>=0?IDC_HAND:IDC_ARROW));
    if(at!=startHot) { startHot=at; InvalidateRect(canvas,NULL,FALSE); TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,canvas,0}; TrackMouseEvent(&track); }
}
static void start_click(int x,int y) {
    int at=start_at(x,y); startHot=-1;
    if(at==START_NEW) command(NEW); else if(at==START_OPEN) command(OPEN); else if(at==START_LEARN) command(LESSONS);
    else if(at>=START_RECENT) recent_open(startList[at-START_RECENT]);
}
/* An empty project stands behind the start page, so no other part of
   VisualC has to know that nothing is open. */
static void close_project(void) {
    if(!new_project(KIND_WINDOW,projectKinds[0].start)) return;
    startCount=recent_list(startList); startHot=-1; closed=1;
    title(); arrange(); sync_props(); SetFocus(canvas); note(L"Project closed    •    Ctrl+N  New project    |    Ctrl+O  Open project");
}
