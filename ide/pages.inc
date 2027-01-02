/* Controls on the pages of tab controls. A control stores the name of its tab
   control and the number of its page. Where it is dropped decides both, so
   nobody has to fill them in. The designer shows one page at a time. */
static int pages_of(const Widget *tabs) {
    int n=1; for(PCWSTR p=tabs->text;*p;p++) n+=*p=='|';
    return n;
}
static int page_now(const Widget *tabs) { return clamp(tabs->turned?tabs->turned:max(1,tabs->pick),1,pages_of(tabs)); }
static int holder_of(int i) {
    if(*doc.controls[i].holder) for(int j=0;j<doc.count;j++) if(j!=i && type_of(doc.controls[j].kind)==KT_TABS && !wcscmp(doc.controls[j].name,doc.controls[i].holder)) return j;
    return -1;
}
/* Eight levels are plenty, and a damaged file cannot loop forever. */
static int within(int i,int tabs) {
    for(int n=0;n<8 && i>=0;n++) { i=holder_of(i); if(i==tabs) return 1; }
    return 0;
}
static int on_page(int i) {
    for(int n=0;n<8;n++) {
        int h=holder_of(i); if(h<0) return 1;
        const Widget *tabs=doc.controls+h;
        if(clamp(doc.controls[i].page,1,pages_of(tabs))!=page_now(tabs)) return 0;
        i=h;
    }
    return 1;
}
static void turn_to(int i) {
    for(int n=0;n<8;n++) {
        int h=holder_of(i); if(h<0) return;
        doc.controls[h].turned=clamp(doc.controls[i].page,1,pages_of(doc.controls+h)); i=h;
    }
}
/* The same order as in the running program: frames and tab controls behind
   the controls on them, and everything else in front. */
static int layer(int i) {
    int k=type_of(doc.controls[i].kind),depth=0;
    if(k!=8 && k!=KT_TABS) return 100;
    for(int h=i;depth<8 && (h=holder_of(h))>=0;) depth++;
    return 2*depth+(k==KT_TABS);
}
static int *paintOrder,paintRoom;
static void order_items(void) {
    if(paintRoom<doc.count) {
        int *more=realloc(paintOrder,((size_t)doc.count+64)*sizeof *more); if(!more) ExitProcess(ERROR_OUTOFMEMORY);
        paintOrder=more; paintRoom=doc.count+64;
    }
    int n=0,special=0;
    if(hostFile<0) for(int i=0;i<doc.count;i++) if(layer(i)<100) special=1;
    if(special) for(int pass=0;pass<18;pass++) for(int i=0;i<doc.count;i++) if(layer(i)==pass) paintOrder[n++]=i;
    for(int i=0;i<doc.count;i++) if(!special || layer(i)==100) paintOrder[n++]=i;
}
enum { TAB_HEAD=35 }; /* As tall as the row of tabs with the normal font. */
static int tab_width(const Widget *tabs,int i) {
    wchar_t s[220],*ctx; int all=0,own=0,n=0; wcscpy(s,tabs->text);
    for(wchar_t *p=wcstok_s(s,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx)) { int w=max(56,30+(int)wcslen(p)*8); all+=w; if(n++==i) own=w; }
    return all>tabs->w && all?own*tabs->w/all:own;
}
/* The tab below a point of the form, or 0. */
static int header_at(int at,int x,int y) {
    const Widget *t=doc.controls+at;
    if(type_of(t->kind)!=KT_TABS || y<t->y || y>=t->y+min(TAB_HEAD,t->h) || x<t->x) return 0;
    for(int i=0,left=t->x;i<pages_of(t);i++) { left+=tab_width(t,i); if(x<left) return i+1; }
    return 0;
}
/* A control belongs to the front page that lies below its middle. */
static void join_page(int i) {
    Widget *a=doc.controls+i; int x=a->x+a->w/2,y=a->y+a->h/2,best=-1;
    if(hostFile>=0) return;
    for(int j=0;j<doc.count;j++) {
        const Widget *t=doc.controls+j;
        if(j==i || type_of(t->kind)!=KT_TABS || within(j,i) || !on_page(j)) continue;
        if(x<t->x || x>=t->x+t->w || y<t->y+TAB_HEAD || y>=t->y+t->h) continue;
        if(type_of(a->kind)==KT_TABS && a->w*a->h>=t->w*t->h) continue;
        if(best<0 || layer(j)>=layer(best)) best=j;
    }
    if(best<0) { *a->holder=0; a->page=0; }
    else { wcscpy(a->holder,doc.controls[best].name); a->page=page_now(doc.controls+best); }
}
/* Controls follow their tab control when it moves. */
static void follow_tabs(void) {
    for(int again=1,n=0;again && n<9;n++) {
        again=0;
        for(int i=0;i<doc.count;i++) {
            Widget *t=doc.controls+i; int dx=t->x-t->lastX,dy=t->y-t->lastY;
            if(type_of(t->kind)!=KT_TABS || (!dx && !dy)) continue;
            t->lastX=t->x; t->lastY=t->y;
            for(int j=0;j<doc.count;j++) if(holder_of(j)==i) {
                Widget *c=doc.controls+j;
                if(j==doc.sel || c->picked) continue; /* It moved by itself. */
                c->x=clamp(c->x+dx,0,doc.width-c->w); c->y=clamp(c->y+dy,0,doc.height-c->h); again=1;
                if(type_of(c->kind)!=KT_TABS) { c->lastX=c->x; c->lastY=c->y; }
            }
        }
    }
}
static void settle_pages(void) {
    if(hostFile>=0) return;
    /* Only what was moved can change its page. Overlapping tab controls would
       otherwise steal a control when one of its properties changes. */
    for(int i=0;i<doc.count;i++) {
        Widget *a=doc.controls+i;
        if((i==doc.sel || (doc.sel>=0 && a->picked)) && on_page(i) && (a->x!=a->lastX || a->y!=a->lastY || type_of(a->kind)==KT_TABS)) join_page(i);
    }
    follow_tabs();
    for(int i=0;i<doc.count;i++) { doc.controls[i].lastX=doc.controls[i].x; doc.controls[i].lastY=doc.controls[i].y; }
}
/* Deleting or copying a tab control takes its controls along. */
static int goes_along(int i) {
    for(int n=0;n<8 && i>=0;n++) { i=holder_of(i); if(i>=0 && (i==doc.sel || (doc.sel>=0 && doc.controls[i].picked))) return 1; }
    return 0;
}
static void rename_holder(PCWSTR old,PCWSTR now) {
    for(int i=0;i<doc.count;i++) if(*old && !wcscmp(doc.controls[i].holder,old)) wcscpy(doc.controls[i].holder,now);
}
