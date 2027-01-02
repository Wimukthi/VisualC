/* The window of a code tab. Only the rows on screen are measured, colored
   and drawn, so the length of the file does not matter. */
typedef struct { int line,from,to,y; } Row;
enum { ROWS_MAX=600, GLUE=64 };
static Row rows[ROWS_MAX];
static const Code *rowsOf;
static int rowCount,rowHigh=18,average=8;
static HDC ruler;
static short glyphs[65536];
static int *edges,edgeRoom; /* The left edge of every character of a row, from measure_row. */
static PaintBuffer codeBuffer;
static int overtype,pulling,pulled,clicks,wordFrom,wordTo,dropAt=-1;
static int code_margin(void) { return dip(10); }
/* Characters that combine with their neighbors are measured and drawn together. */
static int combines(wchar_t k) {
    if(k<0x300) return 0;
    return k<=0x36f || (k>=0x483 && k<=0x489) || (k>=0x590 && k<=0x109f) || (k>=0x1100 && k<=0x11ff) || (k>=0x1780 && k<=0x17ff) || (k>=0x1a00 && k<=0x1cff) ||
        (k>=0x200b && k<=0x200f) || (k>=0x202a && k<=0x202e) || (k>=0x20d0 && k<=0x20ff) || (k>=0xd800 && k<=0xdfff) || (k>=0xfb1d && k<=0xfdff) || (k>=0xfe00 && k<=0xfe2f) || (k>=0xfe70 && k<=0xfeff);
}
static int glyph_width(wchar_t k) {
    if(glyphs[k]<0) { SIZE s={0}; GetTextExtentPoint32W(ruler,&k,1,&s); glyphs[k]=(short)clamp((int)s.cx,0,30000); }
    return glyphs[k];
}
static void code_font(HFONT font) {
    if(!ruler) ruler=CreateCompatibleDC(NULL);
    SelectObject(ruler,font); memset(glyphs,-1,sizeof glyphs);
    TEXTMETRICW tm; GetTextMetricsW(ruler,&tm); rowHigh=max(4,(int)(tm.tmHeight+tm.tmExternalLeading)+dip(2)); average=max(1,(int)tm.tmAveCharWidth);
    for(int k=0;k<32;k++) glyphs[k]=(short)average;
    for(int i=0;i<3;i++) { codes[i].rowsKnown=0; codes[i].wide=0; }
}
static int tab_room(void) { return max(1,(int)options.spaces)*glyph_width(' '); }
/* Returns how many characters were measured. A limit stops early. */
static int measure_row(const Code *c,int from,int to,int limit) {
    if(to-from+1>edgeRoom) { int room=to-from+1024; int *more=realloc(edges,(size_t)room*sizeof *more); if(!more) { to=from+edgeRoom-1; if(to<from) return 0; } else { edges=more; edgeRoom=room; } }
    int x=0,i=from; edges[0]=0;
    while(i<to && x<=limit) {
        wchar_t k=letter_of(c,i);
        if(k!='\t' && (combines(k) || (i+1<to && combines(letter_of(c,i+1))))) {
            wchar_t part[GLUE]; int n=0,sums[GLUE]={0}; SIZE s={0};
            do { part[n]=letter_of(c,i+n); n++; } while(n<GLUE-1 && i+n<to && (combines(letter_of(c,i+n)) || (i+n+1<to && combines(letter_of(c,i+n+1)) && letter_of(c,i+n)!='\t')));
            if(n>1 && IS_HIGH_SURROGATE(part[n-1])) n--;
            GetTextExtentExPointW(ruler,part,n,0,NULL,sums,&s);
            for(int j=0;j<n;j++) edges[i-from+j+1]=x+max(sums[j],j?sums[j-1]:0);
            x=edges[i-from+n]; i+=n; continue;
        }
        x+=k=='\t'?tab_room()-x%tab_room():glyph_width(k); edges[++i-from]=x;
    }
    return i-from;
}
static int code_width(const Code *c) { RECT r; GetClientRect(c->w,&r); return max(1,(int)r.right-2*code_margin()); }
/* Where the next row of a wrapped line starts. */
static int wrap_at(const Code *c,int from,int end) {
    if(!options.wrap) return end;
    int room=max(code_width(c),4*average),n=measure_row(c,from,end,room),fit=n;
    while(fit>1 && edges[fit]>room) fit--;
    if(from+fit>=end) return end;
    for(int k=fit;k>fit/3 && k>0;k--) { wchar_t a=letter_of(c,from+k-1); if(a==' ' || a=='\t' || a==',' || a==';') { while(from+k<end && letter_of(c,from+k)==' ') k++; return from+k; } }
    while(fit>1 && combines(letter_of(c,from+fit))) fit--;
    return from+fit;
}
static int next_row(const Code *c,int *line,int *at) {
    int b=begin_of(c,*line),end=end_of(c,*line),next=wrap_at(c,b+*at,end);
    if(next<end) { *at=next-b; return 1; }
    int l=next_line(c,*line); if(l>=c->lines) return 0;
    *line=l; *at=0; return 1;
}
/* The start of the row that holds a place of a line. */
static int row_start_of(const Code *c,int line,int at) {
    int b=begin_of(c,line),end=end_of(c,line),from=b; if(!options.wrap) return 0;
    for(;;) { int next=wrap_at(c,from,end); if(next>=end || next>b+at) return from-b; from=next; }
}
static int prior_row(const Code *c,int *line,int *at) {
    if(*at>0) { *at=row_start_of(c,*line,*at-1); return 1; }
    if(*line<=0) return 0;
    *line=prior_line(c,*line); *at=row_start_of(c,*line,INT_MAX/2-begin_of(c,*line)); return 1;
}
static int rows_fit(const Code *c) { RECT r; GetClientRect(c->w,&r); return max(1,(int)r.bottom/rowHigh); }
/* Lists the rows in view. Everything that needs a place on screen asks here. */
static void lay_rows(Code *c) {
    if(rowsOf==c && c->rowsKnown) return;
    RECT r; GetClientRect(c->w,&r); int line=c->top,at=c->topAt,y=0; rowCount=0; rowsOf=c; c->rowsKnown=1;
    if(!c->lines) return;
    do {
        int b=begin_of(c,line); rows[rowCount]=(Row){line,b+at,wrap_at(c,b+at,end_of(c,line)),y}; rowCount++; y+=rowHigh;
    } while(y<r.bottom && rowCount<ROWS_MAX && next_row(c,&line,&at));
}
static int row_with(Code *c,int pos) {
    lay_rows(c); int pick=-1;
    for(int i=0;i<rowCount;i++) if(pos>=rows[i].from && pos<=rows[i].to) pick=i; /* The start of a wrapped row wins over the end of the one above. */
    return pick;
}
static POINT place_of(Code *c,int pos) {
    pos=clamp(pos,0,c->size); int i=row_with(c,pos),line=row_of(c,pos);
    if(i<0) return (POINT){code_margin(),line<c->top || (line==c->top && pos<begin_of(c,line)+c->topAt)?-10000:30000};
    measure_row(c,rows[i].from,pos,INT_MAX); return (POINT){code_margin()-c->left+edges[pos-rows[i].from],rows[i].y};
}
static int is_stop(const Code *c,int pos) { /* Whether the caret may stand here. */
    wchar_t k=letter_of(c,pos); WORD kind=0; if(k<0x300) return 1;
    if(IS_LOW_SURROGATE(k) && IS_HIGH_SURROGATE(letter_of(c,pos-1))) return 0;
    if(k==0x200d || letter_of(c,pos-1)==0x200d || (k>=0xfe00 && k<=0xfe0f)) return 0;
    return !combines(k) || !GetStringTypeW(CT_CTYPE3,&k,1,&kind) || !(kind&(C3_NONSPACING|C3_VOWELMARK));
}
static int step_over(const Code *c,int pos,int d) { do pos+=d; while(pos>0 && pos<c->size && !is_stop(c,pos)); return clamp(pos,0,c->size); }
static int pos_in_row(const Code *c,int from,int to,int x) {
    int n=measure_row(c,from,to,x+average*4),lo=0,hi=n;
    while(lo<hi) { int mid=(lo+hi+1)/2; if(edges[mid]<=x) lo=mid; else hi=mid-1; }
    if(lo<n && x-edges[lo]>edges[lo+1]-x) lo++;
    while(lo>0 && from+lo<to && !is_stop(c,from+lo)) lo--;
    return from+lo;
}
static int pos_at(Code *c,int x,int y) {
    lay_rows(c); if(!rowCount) return 0;
    int i=clamp(y/rowHigh,0,rowCount-1); if(y<0) i=0;
    int to=rows[i].to; if(options.wrap && to<end_of(c,rows[i].line)) to--; /* The end belongs to the next row. */
    return pos_in_row(c,rows[i].from,max(rows[i].from,to),x-code_margin()+c->left);
}
static void code_caret(Code *c) {
    if(GetFocus()!=c->w) return;
    POINT p=place_of(c,dropAt>=0?dropAt:c->caret); SetCaretPos(p.x-dip(1)/2,p.y);
}
/* The last place the first row may take. */
static void clamp_top(Code *c) {
    c->top=clamp(c->top,0,c->lines-1); if(is_hidden(c,c->top)) { c->top=c->gaps[gap_before(c,c->top)].line; c->topAt=0; }
    if(c->topAt) c->topAt=row_start_of(c,c->top,c->topAt);
    int line=c->lines-1,at=0,n=rows_fit(c)-1; if(is_hidden(c,line)) line=c->gaps[gap_before(c,line)].line;
    if(shown_index(c,c->top)+n<lines_shown(c)-1 && !options.wrap) return;
    at=row_start_of(c,line,INT_MAX/2-begin_of(c,line));
    while(n-->0 && prior_row(c,&line,&at)) {}
    if(c->top>line || (c->top==line && c->topAt>at)) { c->top=line; c->topAt=at; }
}
static void code_bars(Code *c) {
    static int busy; if(busy || !c->w) return;
    busy=1; RECT r; GetClientRect(c->w,&r);
    SCROLLINFO s={sizeof s,SIF_RANGE|SIF_PAGE|SIF_POS,0,lines_shown(c)-1,(UINT)rows_fit(c),shown_index(c,c->top),0}; SetScrollInfo(c->w,SB_VERT,&s,TRUE);
    int wide=options.wrap?0:max(c->wide,(int)min((long long)c->longest*average,100000000))+2*code_margin()+average;
    c->left=clamp(c->left,0,max(0,wide-(int)r.right)); s=(SCROLLINFO){sizeof s,SIF_RANGE|SIF_PAGE|SIF_POS,0,max(0,wide-1),(UINT)r.right,c->left,0}; SetScrollInfo(c->w,SB_HORZ,&s,TRUE);
    busy=0;
}
static void code_moved(Code *c) { /* Another part of the text is in view. */
    c->rowsKnown=0; code_bars(c); InvalidateRect(c->w,NULL,FALSE); code_caret(c);
    SendMessageW(GetParent(c->w),WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(c->w),EN_VSCROLL),(LPARAM)c->w);
}
static void scroll_rows_by(Code *c,int n) {
    int top=c->top,at=c->topAt;
    if(!options.wrap) { c->top=line_shown(c,clamp(shown_index(c,c->top)+n,0,lines_shown(c)-1)); c->topAt=0; }
    else { int step=n<0?-1:1; for(n=min(abs(n),2000);n>0;n--) if(!(step<0?prior_row(c,&c->top,&c->topAt):next_row(c,&c->top,&c->topAt))) break; }
    clamp_top(c); if(c->top!=top || c->topAt!=at) code_moved(c);
}
static void show_caret(Code *c) {
    int l=row_of(c,c->caret),at=c->caret-begin_of(c,l),page=rows_fit(c); show_line(c,l); lay_rows(c);
    int i=row_with(c,c->caret),top=c->top,topAt=c->topAt,left=c->left;
    if(i<0 || i>=page) {
        /* One row away scrolls by a row. Farther places come to the middle. */
        int line=l,a=row_start_of(c,l,at),near_=0; int k=line,b=a; if(prior_row(c,&k,&b) && row_with(c,begin_of(c,k)+b)>=0) near_=1;
        k=line; b=a; if(i<0 && next_row(c,&k,&b) && k==c->top && b==c->topAt) near_=-1;
        int back=i>=page || near_>0?page-1:near_<0?0:page/3;
        while(back-->0 && prior_row(c,&line,&a)) {}
        c->top=line; c->topAt=a; clamp_top(c); c->rowsKnown=0;
    }
    if(!options.wrap) {
        POINT p=place_of(c,c->caret); int x=p.x+c->left-code_margin(),room=code_width(c);
        if(x<c->left) c->left=max(0,x-room/4); else if(x>c->left+room-average) { c->left=x-room*3/4; c->wide=max(c->wide,x); }
    } else c->left=0;
    if(c->top!=top || c->topAt!=topAt || c->left!=left) code_moved(c); else code_caret(c);
}
static void go_to(Code *c,int pos,int keep) {
    c->caret=clamp(pos,0,c->size); if(!keep) c->anchor=c->caret;
    c->flowing=0; InvalidateRect(c->w,NULL,FALSE); show_caret(c);
}
static int kind_of(wchar_t k) { return !k || k=='\r'?0:k==' ' || k=='\t'?1:wordch(k) || k>=0x300?2:3; }
static int word_step(const Code *c,int pos,int d) {
    if(d>0) {
        int k=kind_of(letter_of(c,pos)); if(!k) return min(c->size,pos+1);
        while(pos<c->size && kind_of(letter_of(c,pos))==k) pos++;
        while(kind_of(letter_of(c,pos))==1) pos++;
        return pos;
    }
    if(pos<=0) return 0;
    if(!kind_of(letter_of(c,pos-1))) return pos-1;
    while(pos && kind_of(letter_of(c,pos-1))==1) pos--;
    int k=pos?kind_of(letter_of(c,pos-1)):0; while(pos && k && kind_of(letter_of(c,pos-1))==k) pos--;
    return pos;
}
static void move_rows(Code *c,int n,int keep) {
    int l=row_of(c,c->caret),at=row_start_of(c,l,c->caret-begin_of(c,l)),b=begin_of(c,l);
    if(c->goal<0) { measure_row(c,b+at,c->caret,INT_MAX); c->goal=edges[c->caret-b-at]; }
    int goal=c->goal,step=n<0?-1:1,moved=0;
    if(!options.wrap) { int k=clamp(shown_index(c,l)+n,0,lines_shown(c)-1); moved=k!=shown_index(c,l); l=line_shown(c,k); at=0; }
    else for(n=abs(n);n>0 && (step<0?prior_row(c,&l,&at):next_row(c,&l,&at));n--) moved=1;
    b=begin_of(c,l); int to=wrap_at(c,b+at,end_of(c,l)); if(to<end_of(c,l)) to--;
    go_to(c,moved?pos_in_row(c,b+at,max(b+at,to),goal):step<0?0:c->size,keep); c->goal=goal;
}
static int select_from(const Code *c) { return min(c->caret,c->anchor); }
static int select_to(const Code *c) { return max(c->caret,c->anchor); }
static void copy_selection(Code *c) {
    int a=select_from(c),b=select_to(c); if(a==b || !OpenClipboard(c->w)) return;
    int lines=row_of(c,b)-row_of(c,a); HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,((size_t)(b-a)+(size_t)lines+1)*sizeof(wchar_t)); wchar_t *o=h?GlobalLock(h):NULL;
    if(o) {
        for(int i=a;i<b;i++) { wchar_t k=letter_of(c,i); *o++=k; if(k=='\r') *o++='\n'; }
        *o=0; GlobalUnlock(h); EmptyClipboard(); if(!SetClipboardData(CF_UNICODETEXT,h)) GlobalFree(h);
    }
    CloseClipboard();
}
static void paste_clipboard(Code *c) {
    if(!OpenClipboard(c->w)) return;
    HGLOBAL h=GetClipboardData(CF_UNICODETEXT); PCWSTR s=h?GlobalLock(h):NULL;
    if(s) { size_t n=wcsnlen(s,GlobalSize(h)/sizeof(wchar_t)); if(n<INT_MAX/4) replace_text(c,select_from(c),select_to(c),s,(int)n,0); GlobalUnlock(h); }
    CloseClipboard(); show_caret(c);
}
static int code_key(Code *c,int key) {
    int ctrl=GetKeyState(VK_CONTROL)<0,shift=GetKeyState(VK_SHIFT)<0,a=select_from(c),b=select_to(c),l=row_of(c,c->caret),from=begin_of(c,l);
    if(GetKeyState(VK_MENU)<0) return 0;
    switch(key) {
    case VK_LEFT: c->goal=-1; go_to(c,ctrl?word_step(c,c->caret,-1):a!=b && !shift?a:step_over(c,c->caret,-1),shift); break;
    case VK_RIGHT: c->goal=-1; go_to(c,ctrl?word_step(c,c->caret,1):a!=b && !shift?b:step_over(c,c->caret,1),shift); break;
    case VK_UP: if(ctrl) scroll_rows_by(c,-1); else move_rows(c,-1,shift); break;
    case VK_DOWN: if(ctrl) scroll_rows_by(c,1); else move_rows(c,1,shift); break;
    case VK_PRIOR: case VK_NEXT: if(ctrl) return 0; scroll_rows_by(c,(key==VK_NEXT?1:-1)*(rows_fit(c)-1)); move_rows(c,(key==VK_NEXT?1:-1)*(rows_fit(c)-1),shift); break;
    case VK_HOME: {
        int first_=from+row_start_of(c,l,c->caret-from),text_=first_; if(first_==from) while(letter_of(c,text_)==' ' || letter_of(c,text_)=='\t') text_++;
        c->goal=-1; go_to(c,ctrl?0:c->caret==text_?first_:text_,shift); break;
    }
    case VK_END: {
        int end=end_of(c,l),row=from+row_start_of(c,l,c->caret-from),to=wrap_at(c,row,end); if(to<end) to--;
        c->goal=-1; go_to(c,ctrl?c->size:to,shift); break;
    }
    case VK_BACK:
        if(a==b) a=ctrl?word_step(c,a,-1):a-1; /* One mark of a combined letter at a time. */
        if(a<0) break;
        if(!ctrl && b-a==1 && IS_LOW_SURROGATE(letter_of(c,a)) && a) a--;
        replace_text(c,a,b,L"",0,b-a==1); show_caret(c); break;
    case VK_DELETE:
        if(shift) { if(a!=b) { copy_selection(c); replace_text(c,a,b,L"",0,0); } } else { if(a==b) b=ctrl?word_step(c,b,1):step_over(c,b,1); replace_text(c,a,b,L"",0,0); }
        show_caret(c); break;
    case VK_INSERT: if(ctrl) copy_selection(c); else if(shift) paste_clipboard(c); else { overtype=!overtype; SendMessageW(c->w,WM_SETFOCUS,0,0); note(overtype?L"Typing replaces text    •    Insert switches back":L"Typing inserts text"); } break;
    default:
        if(!ctrl) return 0;
        if(key=='C') copy_selection(c);
        else if(key=='X') { if(a!=b) { copy_selection(c); replace_text(c,a,b,L"",0,0); show_caret(c); } }
        else if(key=='V') paste_clipboard(c);
        else if(key=='Z' || key=='Y') { if(take_back(c,key=='Y' || shift)) show_caret(c); }
        else if(key=='A') { c->anchor=0; c->caret=c->size; InvalidateRect(c->w,NULL,FALSE); code_caret(c); }
        else return 0;
    }
    return 1;
}
static void type_letter(Code *c,wchar_t k) {
    int a=select_from(c),b=select_to(c); if((k<32 && k!='\t' && k!='\r') || k==127) return;
    if(overtype && a==b && k!='\r' && b<end_of(c,row_of(c,b))) b=step_over(c,b,1);
    int pair=IS_LOW_SURROGATE(k); replace_text(c,a,b,&k,1,1); if(pair) c->flowing=1;
    show_caret(c);
}
/* Colors. One byte for every character between two places of a line. */
static unsigned char *tints; static int tintRoom;
static int is_keyword(const wchar_t *s,int n) {
    static struct { wchar_t word[12]; int size; } *set; static int count;
    if(!set) { set=calloc(80,sizeof *set); if(!set) return 0; for(PCWSTR p=keywords;*p && count<80;) { p+=wcsspn(p,L" "); int k=(int)wcscspn(p,L" "); if(k && k<12) { wmemcpy(set[count].word,p,(size_t)k); set[count++].size=k; } p+=k; } }
    for(int i=0;i<count;i++) if(set[i].size==n && *set[i].word==*s && !wmemcmp(set[i].word,s,(size_t)n)) return 1;
    return 0;
}
static int tint_line(Code *c,int line,int from,int to) {
    if(to-from>tintRoom) { unsigned char *more=realloc(tints,(size_t)(to-from)+1024); if(!more) return 0; tints=more; tintRoom=to-from+1024; }
    memset(tints,CODE_TEXT,(size_t)(to-from)); if(!options.syntax) return 1;
    int i=begin_of(c,line),end=end_of(c,line),in=*inside_of(c,line);
    while(i<min(end,to)) {
        int start=i,tint=CODE_TEXT; wchar_t k=letter_of(c,i);
        if(in || (k=='/' && letter_of(c,i+1)=='*')) {
            if(!in) i+=2;
            while(i<end && !(letter_of(c,i)=='*' && letter_of(c,i+1)=='/')) i++;
            i=min(end,i+2); in=0; tint=CODE_COMMENT;
        } else if(k=='/' && letter_of(c,i+1)=='/') { i=end; tint=CODE_COMMENT; }
        else if(k=='"' || k=='\'') { i++; while(i<end) { wchar_t q=letter_of(c,i++); if(q=='\\') i++; else if(q==k) break; } i=min(i,end); tint=CODE_STRING; }
        else if(wordch(k) || k=='#') {
            wchar_t word[16]; int n=0; i++; while(i<end && wordch(letter_of(c,i))) i++;
            if(iswdigit(k)) tint=CODE_NUMBER; else if(k=='#') tint=CODE_DIRECTIVE;
            else {
                if(i-start<12) for(n=0;start+n<i;n++) word[n]=letter_of(c,start+n);
                if(n && is_keyword(word,n)) tint=CODE_KEYWORD; else if(letter_of(c,i)=='(' || letter_of(c,start-1)=='>') tint=CODE_CALL;
            }
        } else i++;
        if(tint!=CODE_TEXT) for(int j=max(start,from);j<min(i,to);j++) tints[j-from]=(unsigned char)tint;
    }
    return 1;
}
/* The color of one place, for the tests. */
static COLORREF color_at(Code *c,int pos) { int l=row_of(c,pos); follow_comments(c,l); return tint_line(c,l,pos,pos+1)?code[tints[0]]:0; }
static void wave(HDC dc,int x,int to,int y,COLORREF color) {
    HPEN pen=CreatePen(PS_SOLID,max(1,dip(1)),color),old=SelectObject(dc,pen); int high=dip(2),step=dip(2),up=0; MoveToEx(dc,x,y+high,NULL);
    for(int k=x+step;k<to+step;k+=step) { up=!up; LineTo(dc,min(k,to),up?y:y+high); }
    SelectObject(dc,old); DeleteObject(pen);
}
static int row_mark(int line);
static int codePaints; /* Counted for the tests. */
static void paint_code(Code *c,HDC dc,RECT clip) {
    codePaints++; RECT area; GetClientRect(c->w,&area); HBRUSH brush=GetStockObject(DC_BRUSH); COLORREF paper=code[CODE_BACK];
    lay_rows(c); if(rowCount) follow_comments(c,rows[rowCount-1].line);
    SetDCBrushColor(dc,paper); FillRect(dc,&clip,brush); SetBkMode(dc,TRANSPARENT); SelectObject(dc,GetCurrentObject(ruler,OBJ_FONT));
    int a=select_from(c),b=select_to(c),wide=c->wide; COLORREF picked=blend(blue,paper,GetFocus()==c->w || finding?38:20);
    for(int i=0;i<rowCount;i++) {
        Row r=rows[i]; if(r.y>=clip.bottom || r.y+rowHigh<=clip.top) continue;
        int x0=code_margin()-c->left,n=measure_row(c,r.from,r.to,c->left+(int)area.right),mark=row_mark(r.line);
        if(r.from+n==r.to) wide=max(wide,edges[n]);
        if(mark) { RECT band={0,r.y,area.right,r.y+rowHigh}; SetDCBrushColor(dc,blend(mark>1?RGB(222,174,22):RGB(230,45,65),paper,40)); FillRect(dc,&band,brush); }
        if(a<b && a<=r.to && b>r.from) {
            int from=clamp(a-r.from,0,n),to=clamp(b-r.from,0,n); RECT s={x0+edges[from],r.y,x0+edges[to],r.y+rowHigh};
            if(b>r.to && r.to==end_of(c,r.line)) s.right+=average/2+1; /* The line end is part of the selection. */
            SetDCBrushColor(dc,picked); FillRect(dc,&s,brush);
        }
        int lo=0,hi=n; while(lo<hi) { int mid=(lo+hi)/2; if(x0+edges[mid+1]<=clip.left) lo=mid+1; else hi=mid; }
        int from=lo,to=n; lo=from; hi=n; while(lo<hi) { int mid=(lo+hi)/2; if(x0+edges[mid]<clip.right) lo=mid+1; else hi=mid; }
        to=lo; while(from>0 && combines(letter_of(c,r.from+from))) from--;
        if(from<to && tint_line(c,r.line,r.from+from,r.from+to)) for(int k=from;k<to;) {
            /* Runs of one color go out in one call, at the measured places. */
            wchar_t text[256]; int dx[256],m=0,start=k,tint=tints[k-from],joined=combines(letter_of(c,r.from+k)) || (k+1<to && combines(letter_of(c,r.from+k+1)));
            while(k<to && m<255 && tints[k-from]==tint) {
                wchar_t l=letter_of(c,r.from+k); int j=combines(l) || (k+1<to && combines(letter_of(c,r.from+k+1))); if(j!=joined) break;
                text[m]=l<32?' ':l; dx[m++]=edges[k+1]-edges[k]; k++;
            }
            SetTextColor(dc,code[tint]); ExtTextOutW(dc,x0+edges[start],r.y+dip(1),0,NULL,text,(UINT)m,joined?NULL:dx);
        }
        int fold=r.to==end_of(c,r.line)?fold_at(c,r.line):-1;
        if(fold>=0) {
            PCWSTR s=c->folds[fold].tail?L" ... }":L" ... "; SIZE size; GetTextExtentPoint32W(dc,s,(int)wcslen(s),&size); int x=x0+edges[n]+average/2;
            RECT f={x,r.y+dip(2),x+size.cx+average/2,r.y+rowHigh-dip(1)}; SetDCBrushColor(dc,blend(code[CODE_TEXT],paper,16)); FillRect(dc,&f,brush); SetTextColor(dc,blend(code[CODE_TEXT],paper,70)); ExtTextOutW(dc,x,r.y+dip(1),0,NULL,s,(UINT)wcslen(s),NULL);
        }
        if(c->w==app->source) for(int j=0;j<problems_here();j++) {
            const Problem *p=problems+j; if(p->start>r.to || p->end<r.from || (p->end==r.from && p->start<p->end)) continue;
            int s=clamp(p->start-r.from,0,n),t=clamp(p->end-r.from,0,n); wave(dc,x0+edges[s],max(x0+edges[t],x0+edges[s]+average),r.y+rowHigh-dip(3),p->error?RGB(238,70,85):RGB(232,150,30));
        }
    }
    if(wide>c->wide) { c->wide=wide; if(!options.wrap && wide>c->longest*average) PostMessageW(c->w,WM_APP+1,0,0); }
}
static void drag_to(Code *c,int x,int y) {
    int pos=pos_at(c,x,y);
    if(pulling==2) { dropAt=pos; code_caret(c); return; }
    if(clicks>1) {
        int from=pos,to=pos;
        if(clicks==2) { int k=kind_of(letter_of(c,pos)); while(from>0 && kind_of(letter_of(c,from-1))==k && k) from--; while(to<c->size && kind_of(letter_of(c,to))==k && k) to++; }
        else { int l=row_of(c,pos); from=begin_of(c,l); to=min(c->size,end_of(c,l)+1); }
        if(from<wordFrom) { c->anchor=wordTo; c->caret=from; } else { c->anchor=wordFrom; c->caret=max(to,wordTo); }
    } else c->caret=pos;
    c->goal=-1; c->flowing=0; InvalidateRect(c->w,NULL,FALSE); code_caret(c);
}
static void press_code(Code *c,int x,int y,int again) {
    static DWORD at; static POINT where; DWORD now=GetMessageTime(); int near_=abs(x-where.x)<dip(5) && abs(y-where.y)<dip(5);
    clicks=again?2:now-at<GetDoubleClickTime() && near_ && clicks==2?3:1; at=now; where=(POINT){x,y};
    SetFocus(c->w); SetCapture(c->w); int pos=pos_at(c,x,y),a=select_from(c),b=select_to(c); pulled=0;
    if(clicks==1 && a<b && pos>=a && pos<b && GetKeyState(VK_SHIFT)>=0) { pulling=3; return; } /* A press on the selection may start to move it. */
    pulling=1; SetTimer(c->w,1,40,NULL); c->flowing=0; c->goal=-1;
    if(clicks==1) go_to(c,pos,GetKeyState(VK_SHIFT)<0);
    else { wordFrom=wordTo=pos; if(clicks==2) { int k=kind_of(letter_of(c,pos)); while(k && wordFrom>0 && kind_of(letter_of(c,wordFrom-1))==k) wordFrom--; while(k && wordTo<c->size && kind_of(letter_of(c,wordTo))==k) wordTo++; } else { int l=row_of(c,pos); wordFrom=begin_of(c,l); wordTo=min(c->size,end_of(c,l)+1); } drag_to(c,x,y); }
}
static void drop_text(Code *c,int copy) {
    int a=select_from(c),b=select_to(c),to=dropAt; dropAt=-1; if(to<0 || (to>=a && to<=b)) { code_caret(c); return; }
    wchar_t *t=malloc(((size_t)(b-a)+1)*sizeof *t); if(!t) return;
    int n=copy_text(c,a,b,t);
    if(copy) replace_text(c,to,to,t,n,0);
    else { /* One edit over the whole stretch, so one undo returns it. */
        int from=min(a,to),end=max(b,to); wchar_t *all=malloc(((size_t)(end-from)+1)*sizeof *all); if(!all) { free(t); return; }
        int k=0; if(to<a) { wmemcpy(all,t,(size_t)n); k=n; k+=copy_text(c,to,a,all+k); } else { k=copy_text(c,b,to,all); wmemcpy(all+k,t,(size_t)n); k+=n; }
        replace_text(c,from,end,all,k,0); free(all); if(to>b) to-=n;
    }
    c->anchor=to; c->caret=to+n; free(t); InvalidateRect(c->w,NULL,FALSE); show_caret(c);
}
static void editor_size(int step);
static LRESULT CALLBACK code_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    Code *c=code_of(w); int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
    if(c->w!=w || !c->text) return DefWindowProcW(w,msg,wp,lp);
    switch(msg) {
    case WM_GETDLGCODE: return DLGC_WANTALLKEYS|DLGC_WANTCHARS|DLGC_WANTARROWS;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps),dc=begin_buffer(&codeBuffer,target,ps.rcPaint);
        HideCaret(w); paint_code(c,dc,ps.rcPaint); present_buffer(&codeBuffer,dc,target,ps.rcPaint); EndPaint(w,&ps); ShowCaret(w); return 0;
    }
    case WM_PRINTCLIENT: { RECT r; GetClientRect(w,&r); paint_code(c,(HDC)wp,r); return 0; }
    case WM_SIZE: clamp_top(c); c->rowsKnown=0; code_bars(c); InvalidateRect(w,NULL,FALSE); code_caret(c); return 0;
    case WM_APP+1: code_bars(c); return 0;
    case WM_SETFONT: code_font((HFONT)wp); SendMessageW(w,WM_SIZE,0,0); return 0;
    case WM_SETFOCUS: CreateCaret(w,NULL,overtype?average:max(1,dip(1)),rowHigh); code_caret(c); ShowCaret(w); InvalidateRect(w,NULL,FALSE); return 0;
    case WM_KILLFOCUS: DestroyCaret(); c->flowing=0; InvalidateRect(w,NULL,FALSE); return 0;
    case WM_KEYDOWN: if(code_key(c,(int)wp)) return 0; break;
    case WM_CHAR: if(GetKeyState(VK_CONTROL)>=0 || GetKeyState(VK_MENU)<0) type_letter(c,(wchar_t)wp); return 0;
    case WM_IME_STARTCOMPOSITION: { /* The composition window opens at the caret. */
        HMODULE ime=GetModuleHandleW(L"imm32.dll"); FARPROC get=ime?GetProcAddress(ime,"ImmGetContext"):NULL,set=ime?GetProcAddress(ime,"ImmSetCompositionWindow"):NULL,end=ime?GetProcAddress(ime,"ImmReleaseContext"):NULL;
        HIMC (WINAPI *get_)(HWND); BOOL (WINAPI *set_)(HIMC,LPCOMPOSITIONFORM),(WINAPI *end_)(HWND,HIMC); memcpy(&get_,&get,sizeof get); memcpy(&set_,&set,sizeof set); memcpy(&end_,&end,sizeof end);
        HIMC h=get && set && end?get_(w):NULL; if(h) { COMPOSITIONFORM f={.dwStyle=CFS_POINT,.ptCurrentPos=place_of(c,c->caret)}; set_(h,&f); end_(w,h); }
        break;
    }
    case WM_LBUTTONDOWN: press_code(c,x,y,0); return 0;
    case WM_LBUTTONDBLCLK: press_code(c,x,y,1); return 0;
    case WM_MOUSEMOVE:
        if(!pulling || GetCapture()!=w) break;
        if(pulling==3) { pulling=2; SetTimer(w,1,40,NULL); }
        pulled=1; drag_to(c,x,y); return 0;
    case WM_TIMER: if(wp==1 && pulling) {
        POINT p; RECT r; GetCursorPos(&p); ScreenToClient(w,&p); GetClientRect(w,&r);
        if(!pulled) return 0;
        int n=p.y<0?p.y/rowHigh-1:p.y>=r.bottom?(p.y-r.bottom)/rowHigh+1:0; if(n) scroll_rows_by(c,n);
        if(!options.wrap && (p.x<0 || p.x>r.right)) { c->left+=p.x<0?-3*average:3*average; code_bars(c); c->rowsKnown=0; InvalidateRect(w,NULL,FALSE); n=1; }
        if(n) drag_to(c,p.x,clamp(p.y,0,(int)r.bottom-1)); return 0;
    } break;
    case WM_LBUTTONUP: {
        int was=pulling,at=dropAt; pulling=0; KillTimer(w,1); if(GetCapture()==w) ReleaseCapture();
        dropAt=at; /* Losing the mouse cleared it. */
        if(was==2) drop_text(c,GetKeyState(VK_CONTROL)<0); else if(was==3) go_to(c,pos_at(c,x,y),0);
        return 0;
    }
    case WM_CAPTURECHANGED: pulling=0; dropAt=-1; KillTimer(w,1); return 0;
    case WM_MOUSEWHEEL: {
        static int rest; UINT lines=3; if(GET_KEYSTATE_WPARAM(wp)&MK_CONTROL) { editor_size(GET_WHEEL_DELTA_WPARAM(wp)>0?1:-1); return 0; }
        SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&lines,0); int page=lines==WHEEL_PAGESCROLL?rows_fit(c):(int)lines;
        rest-=GET_WHEEL_DELTA_WPARAM(wp)*page; int n=rest/WHEEL_DELTA; rest-=n*WHEEL_DELTA; if(n) scroll_rows_by(c,n); return 0;
    }
    case WM_MOUSEHWHEEL: c->left+=GET_WHEEL_DELTA_WPARAM(wp)*average/20; code_bars(c); code_moved(c); return 0;
    case WM_VSCROLL: {
        SCROLLINFO s={sizeof s,SIF_ALL,0,0,0,0,0}; GetScrollInfo(w,SB_VERT,&s); int page=rows_fit(c);
        switch(LOWORD(wp)) {
        case SB_LINEUP: scroll_rows_by(c,-1); break; case SB_LINEDOWN: scroll_rows_by(c,1); break;
        case SB_PAGEUP: scroll_rows_by(c,1-page); break; case SB_PAGEDOWN: scroll_rows_by(c,page-1); break;
        case SB_THUMBTRACK: case SB_TOP: case SB_BOTTOM: {
            int top=c->top; c->top=line_shown(c,LOWORD(wp)==SB_TOP?0:LOWORD(wp)==SB_BOTTOM?s.nMax:s.nTrackPos); c->topAt=0; clamp_top(c); if(c->top!=top) { code_moved(c); UpdateWindow(w); }
        }
        }
        return 0;
    }
    case WM_HSCROLL: {
        SCROLLINFO s={sizeof s,SIF_ALL,0,0,0,0,0}; GetScrollInfo(w,SB_HORZ,&s); int page=(int)s.nPage;
        switch(LOWORD(wp)) { case SB_LINELEFT: c->left-=4*average; break; case SB_LINERIGHT: c->left+=4*average; break; case SB_PAGELEFT: c->left-=page; break; case SB_PAGERIGHT: c->left+=page; break; case SB_THUMBTRACK: c->left=s.nTrackPos; break; }
        code_bars(c); c->rowsKnown=0; InvalidateRect(w,NULL,FALSE); code_caret(c); return 0;
    }
    case WM_SETTEXT: fill_text(c,lp?(PCWSTR)lp:L""); SendMessageW(w,WM_SIZE,0,0); tell_change(c); return TRUE;
    case WM_GETTEXTLENGTH: return c->size+c->lines-1;
    case WM_GETTEXT: { wchar_t *t=crlf_text(c),*out=(wchar_t *)lp; if(!t || !wp) { free(t); return 0; } size_t n=min(wcslen(t),(size_t)wp-1); wmemcpy(out,t,n); out[n]=0; free(t); return (LRESULT)n; }
    case WM_CUT: copy_selection(c); /* fall through */
    case WM_CLEAR: replace_text(c,select_from(c),select_to(c),L"",0,0); show_caret(c); return 0;
    case WM_COPY: copy_selection(c); return 0;
    case WM_PASTE: paste_clipboard(c); return 0;
    case EM_SETSEL: case EM_EXSETSEL: {
        int from=(int)wp,to=(int)lp; if(msg==EM_EXSETSEL) { from=((CHARRANGE *)lp)->cpMin; to=((CHARRANGE *)lp)->cpMax; }
        c->anchor=from<0?c->caret:min(from,c->size); c->caret=to<0?c->size:min(to,c->size); c->goal=-1; c->flowing=0;
        show_line(c,row_of(c,c->caret)); InvalidateRect(w,NULL,FALSE); code_caret(c); return 0;
    }
    case EM_EXGETSEL: *(CHARRANGE *)lp=(CHARRANGE){select_from(c),select_to(c)}; return 0;
    case EM_REPLACESEL: replace_text(c,select_from(c),select_to(c),(PCWSTR)lp,(int)wcslen((PCWSTR)lp),0); SendMessageW(w,WM_SIZE,0,0); return 0;
    case EM_SCROLLCARET: show_caret(c); return 0;
    case EM_LINEINDEX: { int l=(int)wp<0?row_of(c,c->caret):(int)wp; return l>=c->lines?-1:begin_of(c,l); }
    case EM_LINELENGTH: { int l=row_of(c,(int)wp); return end_of(c,l)-begin_of(c,l); }
    case EM_EXLINEFROMCHAR: return row_of(c,(int)lp<0?c->caret:(int)lp);
    case EM_GETLINECOUNT: return c->lines;
    case EM_GETFIRSTVISIBLELINE: return c->top;
    case EM_CHARFROMPOS: return pos_at(c,((POINT *)lp)->x,((POINT *)lp)->y);
    case EM_POSFROMCHAR: *(POINT *)wp=place_of(c,(int)lp); return 0;
    case EM_CANUNDO: return c->changeAt>0;
    case EM_CANREDO: return c->changeAt<c->changes;
    case EM_UNDO: case EM_REDO: { int r=take_back(c,msg==EM_REDO); if(r) { SendMessageW(w,WM_SIZE,0,0); show_caret(c); } return r; }
    }
    return DefWindowProcW(w,msg,wp,lp);
}
static HWND create_code(int i,int id) {
    static int known; if(!known) { WNDCLASSW k={.style=CS_DBLCLKS,.lpfnWndProc=code_proc,.hInstance=GetModuleHandleW(NULL),.hCursor=LoadCursorW(NULL,IDC_IBEAM),.lpszClassName=L"VisualCCode"}; RegisterClassW(&k); known=1; }
    HWND w=CreateWindowExW(0,L"VisualCCode",NULL,WS_CHILD|WS_CLIPSIBLINGS|WS_VSCROLL|WS_HSCROLL|WS_TABSTOP,0,0,10,10,frame,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    if(!ruler) code_font(GetStockObject(DEFAULT_GUI_FONT));
    codes[i].w=w; codes[i].captured=-1; fill_text(codes+i,L""); return w;
}
