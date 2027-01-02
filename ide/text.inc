/* The text behind a code tab. It stays fast with millions of lines:
   - The characters sit in one block with a gap where the last edit was, so
     typing moves nothing.
   - The start of every line is kept in a second block of the same kind.
     Entries behind the gap count from the end, so an edit leaves them alone.
   - Comments are followed from line to line only as far as the screen needs.
   Lines end with one CR here. Files and the rest of the IDE use CRLF. */
typedef struct { int at,gone,put,caret,anchor; wchar_t *text; } Change; /* text holds what went, then what came. */
typedef struct { int line,last,tail; } Fold; /* line stays in view. line+1 to last are hidden. */
typedef struct {
    HWND w;
    wchar_t *text; int size,gap,room;
    int *starts; unsigned char *inside; int lines,lineGap,lineRoom; /* inside: the line begins in a comment. */
    int staleFrom,staleTo,longest;
    Fold *folds,*gaps; int foldCount,foldRoom,gapCount; /* gaps are the hidden parts without overlaps. */
    Change *history; int changes,changeAt,changeRoom,flowing; size_t historySize;
    int caret,anchor,goal;
    int top,topAt,left,wide; /* topAt is where the first row starts within its line. */
    int version,captured,sourced,editAt,editGone,editPut,rowsKnown;
} Code;
static Code codes[3];
static int wordch(wchar_t c) { return iswalnum(c) || c=='_'; }
static void damage_gutter(void),clamp_top(Code *c),code_bars(Code *c);
static Code *code_of(HWND w) { for(int i=0;i<3;i++) if(codes[i].w==w) return codes+i; return codes; }
static Code *shown_code(void) { return code_of(app?app->source:NULL); }
static wchar_t letter_of(const Code *c,int i) { return i<0 || i>=c->size?0:c->text[i<c->gap?i:i+c->room-c->size]; }
static wchar_t letter(int i) { return letter_of(shown_code(),i); }
static void out_of_memory(void) { vc_message(frame,L"There is not enough memory for this text. Save your work and close other programs.",L"VisualC",MB_OK); }
static void text_gap(Code *c,int to) {
    int hole=c->room-c->size;
    if(to<c->gap) memmove(c->text+to+hole,c->text+to,(size_t)(c->gap-to)*sizeof(wchar_t));
    else if(to>c->gap) memmove(c->text+c->gap,c->text+c->gap+hole,(size_t)(to-c->gap)*sizeof(wchar_t));
    c->gap=to;
}
/* The whole text in one piece, closed with a zero. Valid until the next edit. */
static wchar_t *whole_text(Code *c) {
    static wchar_t nothing[1]; if(!c->text) return nothing;
    if(c->gap!=c->size) text_gap(c,c->size);
    c->text[c->size]=0; return c->text;
}
#define codeText whole_text(shown_code())
static int editor_text(void) { return shown_code()->size; }
/* A piece of the text, without closing the gap. */
static int copy_text(const Code *c,int from,int to,wchar_t *out) {
    from=clamp(from,0,c->size); to=clamp(to,from,c->size); int first=clamp(c->gap-from,0,to-from),hole=c->room-c->size;
    wmemcpy(out,c->text+from,(size_t)first); wmemcpy(out+first,c->text+from+first+hole,(size_t)(to-from-first)); out[to-from]=0; return to-from;
}
static wchar_t *text_copy(const Code *c) {
    wchar_t *t=malloc(((size_t)c->size+1)*sizeof *t); if(t && c->size) copy_text(c,0,c->size,t); else if(t) *t=0;
    return t;
}
static int begin_of(const Code *c,int l) {
    if(l>=c->lines) return c->size;
    return l<c->lineGap?c->starts[l]:c->size-c->starts[l+c->lineRoom-c->lines];
}
static int end_of(const Code *c,int l) { return l+1<c->lines?begin_of(c,l+1)-1:c->size; }
static int row_of(const Code *c,int pos) {
    int lo=0,hi=c->lines;
    while(lo<hi) { int mid=(lo+hi)/2; if(begin_of(c,mid)<=pos) lo=mid+1; else hi=mid; }
    return max(0,lo-1);
}
static unsigned char *inside_of(Code *c,int l) { return c->inside+(l<c->lineGap?l:l+c->lineRoom-c->lines); }
static void line_gap(Code *c,int to) {
    int hole=c->lineRoom-c->lines;
    while(c->lineGap>to) { int l=--c->lineGap; c->starts[l+hole]=c->size-c->starts[l]; c->inside[l+hole]=c->inside[l]; }
    while(c->lineGap<to) { int l=c->lineGap++; c->starts[l]=c->size-c->starts[l+hole]; c->inside[l]=c->inside[l+hole]; }
}
static int line_room(Code *c,int more) {
    if(c->lines+more<=c->lineRoom) return 1;
    int room=c->lines+more+max(1024,c->lines/8),tail=c->lines-c->lineGap,from=c->lineRoom-tail;
    int *s=malloc((size_t)room*sizeof *s); unsigned char *m=malloc((size_t)room); if(!s || !m) { free(s); free(m); return 0; }
    if(c->lines) {
        memcpy(s,c->starts,(size_t)c->lineGap*sizeof *s); memcpy(m,c->inside,(size_t)c->lineGap);
        memcpy(s+room-tail,c->starts+from,(size_t)tail*sizeof *s); memcpy(m+room-tail,c->inside+from,(size_t)tail);
    }
    free(c->starts); free(c->inside); c->starts=s; c->inside=m; c->lineRoom=room; return 1;
}
static int text_room(Code *c,int more) {
    if(c->size+more<=c->room && c->text) return 1;
    if(more>INT_MAX/4-c->size) return 0;
    int room=c->size+more+max(4096,c->size/8),tail=c->size-c->gap; wchar_t *t=malloc(((size_t)room+1)*sizeof *t); if(!t) return 0;
    if(c->text) { wmemcpy(t,c->text,(size_t)c->gap); wmemcpy(t+room-tail,c->text+c->room-tail,(size_t)tail); }
    free(c->text); c->text=t; c->room=room; return 1;
}
/* Folded blocks. The list holds every closed block, also one inside another. */
static int compare_fold(const void *a,const void *b) { return ((const Fold *)a)->line-((const Fold *)b)->line; }
static void folds_changed(Code *c) {
    Fold *g=realloc(c->gaps,((size_t)c->foldCount+1)*sizeof *g); if(!g) c->foldCount=0; else c->gaps=g;
    c->gapCount=0; c->rowsKnown=0; int before=0;
    /* tail counts the hidden lines up to the end of each gap. */
    for(int i=0;i<c->foldCount;i++) {
        const Fold *f=c->folds+i; if(c->gapCount && f->line<=c->gaps[c->gapCount-1].last) continue;
        before+=f->last-f->line; c->gaps[c->gapCount++]=(Fold){f->line,f->last,before};
    }
}
static int gap_before(const Code *c,int l) { /* The last gap whose first line is above l. */
    int lo=0,hi=c->gapCount; while(lo<hi) { int mid=(lo+hi)/2; if(c->gaps[mid].line<l) lo=mid+1; else hi=mid; }
    return lo-1;
}
static int is_hidden(const Code *c,int l) { int g=gap_before(c,l); return g>=0 && l<=c->gaps[g].last; }
static int next_line(const Code *c,int l) { int g=gap_before(c,l+1); return g>=0 && l+1<=c->gaps[g].last?c->gaps[g].last+1:l+1; }
static int prior_line(const Code *c,int l) { int g=gap_before(c,l-1); return g>=0 && l-1<=c->gaps[g].last?c->gaps[g].line:l-1; }
static int lines_shown(const Code *c) { return c->lines-(c->gapCount?c->gaps[c->gapCount-1].tail:0); }
static int shown_index(const Code *c,int l) { int g=gap_before(c,l); return g<0?l:l<=c->gaps[g].last?c->gaps[g].line-(c->gaps[g].tail-(c->gaps[g].last-c->gaps[g].line)):l-c->gaps[g].tail; }
static int line_shown(const Code *c,int index) {
    int lo=0,hi=c->gapCount; /* Gaps whose first line has a smaller number on screen. */
    while(lo<hi) { int mid=(lo+hi)/2; if(shown_index(c,c->gaps[mid].line)<index) lo=mid+1; else hi=mid; }
    return clamp(index+(lo?c->gaps[lo-1].tail:0),0,c->lines-1);
}
static int fold_at(const Code *c,int l) { for(int lo=0,hi=c->foldCount;lo<hi;) { int mid=(lo+hi)/2; if(c->folds[mid].line==l) return mid; if(c->folds[mid].line<l) lo=mid+1; else hi=mid; } return -1; }
static void drop_fold(Code *c,int i) { memmove(c->folds+i,c->folds+i+1,(size_t)(c->foldCount-i-1)*sizeof *c->folds); c->foldCount--; }
static int add_fold(Code *c,Fold f) {
    if(c->foldCount==c->foldRoom) { int room=c->foldRoom?2*c->foldRoom:64; Fold *more=realloc(c->folds,(size_t)room*sizeof *more); if(!more) return 0; c->folds=more; c->foldRoom=room; }
    c->folds[c->foldCount++]=f; return 1;
}
/* A place nobody can see opens the blocks around it. */
static void show_line(Code *c,int l) {
    if(!is_hidden(c,l)) return;
    for(int i=c->foldCount-1;i>=0;i--) if(l>c->folds[i].line && l<=c->folds[i].last) drop_fold(c,i);
    folds_changed(c); InvalidateRect(c->w,NULL,FALSE); if(c->w==app->source) damage_gutter();
}
/* The one function that changes text. */
static int alter(Code *c,int at,int gone,PCWSTR put,int n) {
    int l=row_of(c,at),removed=gone?row_of(c,at+gone)-l:0,added=0;
    for(int i=0;i<n;i++) added+=put[i]=='\r';
    if(!text_room(c,max(0,n-gone)) || !line_room(c,max(0,added-removed))) { out_of_memory(); return 0; }
    line_gap(c,l+1); c->lines-=removed;
    text_gap(c,at); c->size-=gone; wmemcpy(c->text+at,put,(size_t)n); c->gap+=n; c->size+=n;
    for(int i=0;i<n;i++) if(put[i]=='\r') { c->starts[c->lineGap]=at+i+1; c->inside[c->lineGap++]=0; c->lines++; }
    c->staleTo=max(c->staleTo>l?c->staleTo+added-removed:0,l+added); c->staleFrom=min(c->staleFrom,l);
    int edge=l+removed,changed=0;
    for(int i=c->foldCount-1;i>=0;i--) {
        Fold *f=c->folds+i;
        if(f->last<l || (f->line==l && !removed && !added)) continue;
        changed=1; if(f->line>edge) { f->line+=added-removed; f->last+=added-removed; } else drop_fold(c,i);
    }
    if(changed) folds_changed(c);
    if(added<1000) for(int i=l;i<=l+added;i++) c->longest=max(c->longest,end_of(c,i)-begin_of(c,i));
    c->version++; c->rowsKnown=0; c->editAt=at; c->editGone=gone; c->editPut=n; return 1;
}
static void drop_history(Code *c,int from) { while(c->changes>from) { Change *h=c->history+--c->changes; c->historySize-=(size_t)(h->gone+h->put); free(h->text); } }
/* Typing that goes on at the same place joins the last entry, word by word. */
static void record(Code *c,int at,int gone,PCWSTR put,int n,int typed) {
    drop_history(c,c->changeAt); Change *h=c->changes?c->history+c->changes-1:NULL;
    int follows=typed && c->flowing && h;
    if(follows && !gone && !h->gone && at==h->at+h->put && n==1 && *put!='\r' && (wordch(*put) || !wordch(letter_of(c,at-1)))) {
        wchar_t *t=realloc(h->text,((size_t)h->put+1)*sizeof *t); if(t) { h->text=t; t[h->put++]=*put; c->historySize++; return; }
    }
    if(follows && !n && !h->put && gone==1 && at+1==h->at) {
        wchar_t *t=realloc(h->text,((size_t)h->gone+1)*sizeof *t); if(t) { h->text=t; wmemmove(t+1,t,(size_t)h->gone++); *t=letter_of(c,at); h->at=at; c->historySize++; return; }
    }
    /* Very large edits push out the oldest ones. */
    while(c->changes && (c->historySize>150000000 || c->changes>=20000)) {
        int k=c->changes>=20000?1000:1; for(int i=0;i<k;i++) { c->historySize-=(size_t)(c->history[i].gone+c->history[i].put); free(c->history[i].text); }
        memmove(c->history,c->history+k,(size_t)(c->changes-k)*sizeof *c->history); c->changes-=k;
    }
    if(c->changes==c->changeRoom) { int room=c->changeRoom?2*c->changeRoom:64; Change *more=realloc(c->history,(size_t)room*sizeof *more); if(!more) { c->changeAt=c->changes; return; } c->history=more; c->changeRoom=room; }
    Change e={at,gone,n,c->caret,c->anchor,malloc(((size_t)gone+(size_t)n+1)*sizeof(wchar_t))};
    if(e.text) { copy_text(c,at,at+gone,e.text); wmemcpy(e.text+gone,put,(size_t)n); c->history[c->changes++]=e; c->historySize+=(size_t)(gone+n); } else drop_history(c,0);
    c->changeAt=c->changes;
}
static void tell_change(Code *c) {
    clamp_top(c); code_bars(c);
    InvalidateRect(c->w,NULL,FALSE);
    SendMessageW(GetParent(c->w),WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(c->w),EN_CHANGE),(LPARAM)c->w);
}
static void replace_text(Code *c,int from,int to,PCWSTR put,int n,int typed) {
    wchar_t *bare=NULL; int k=0;
    if(wmemchr(put,'\n',(size_t)n)) { /* Lines end with one CR. */
        bare=malloc(((size_t)n+1)*sizeof *bare); if(!bare) { out_of_memory(); return; }
        for(int i=0;i<n;i++) if(put[i]!='\n' || !i || put[i-1]!='\r') bare[k++]=put[i]=='\n'?'\r':put[i];
        put=bare; n=k;
    }
    if(from==to && !n) { free(bare); return; }
    record(c,from,to-from,put,n,typed);
    if(alter(c,from,to-from,put,n)) { c->caret=c->anchor=from+n; c->goal=-1; c->flowing=typed; tell_change(c); }
    free(bare);
}
static int take_back(Code *c,int again) {
    if(again?c->changeAt>=c->changes:c->changeAt<=0) return 0;
    Change *h=c->history+(again?c->changeAt:c->changeAt-1);
    if(!alter(c,h->at,again?h->gone:h->put,again?h->text+h->gone:h->text,again?h->put:h->gone)) return 0;
    c->changeAt+=again?1:-1; c->flowing=0; c->goal=-1;
    if(again) c->caret=c->anchor=h->at+h->put; else { c->caret=h->caret; c->anchor=h->anchor; }
    show_line(c,row_of(c,c->caret)); tell_change(c); return 1;
}
/* Takes over a whole file. Undo starts afresh. */
static void fill_text(Code *c,PCWSTR s) {
    size_t n=wcslen(s); drop_history(c,0); c->changeAt=0; c->foldCount=c->gapCount=0;
    if(n>INT_MAX/4) { out_of_memory(); s=L""; n=0; }
    c->size=c->gap=c->lines=c->lineGap=0; if(!text_room(c,(int)n)) { out_of_memory(); s=L""; }
    wchar_t *o=c->text; int lines=1;
    for(PCWSTR p=s;*p;p++) { if(*p=='\n') { if(p>s && p[-1]=='\r') continue; *o++='\r'; lines++; } else { lines+=*p=='\r'; *o++=*p; } }
    c->size=(int)(o-c->text);
    if(!line_room(c,lines)) { out_of_memory(); c->size=0; lines=1; }
    c->lines=c->lineGap=lines; c->starts[0]=0; c->longest=0; int l=1,from=0;
    for(int i=0;i<c->size;i++) if(c->text[i]=='\r') { c->starts[l++]=i+1; c->longest=max(c->longest,i-from); from=i+1; }
    c->longest=max(c->longest,c->size-from); c->gap=c->size; memset(c->inside,0,(size_t)lines); c->staleFrom=0; c->staleTo=lines;
    c->caret=c->anchor=c->top=c->topAt=c->left=c->wide=0; c->goal=-1; c->flowing=0; c->version++; c->rowsKnown=0; c->editAt=c->editGone=0; c->editPut=c->size;
}
static wchar_t *crlf_text(const Code *c) {
    wchar_t *t=malloc(((size_t)c->size+(size_t)c->lines+1)*sizeof *t),*o=t; if(!t) return NULL;
    int hole=c->room-c->size;
    for(int part=0;part<2;part++) for(int i=part?c->gap:0,to=part?c->size:c->gap;i<to;i++) { wchar_t k=c->text[part?i+hole:i]; *o++=k; if(k=='\r') *o++='\n'; }
    *o=0; return t;
}
/* Brings the editor to a new version of its text as one edit, so undo and
   the place on screen survive. */
static void match_text(Code *c,PCWSTR s) {
    wchar_t *next=malloc((wcslen(s)+1)*sizeof *next),*o=next; if(!next) { out_of_memory(); return; }
    for(PCWSTR p=s;*p;p++) if(*p!='\n' || p==s || p[-1]!='\r') *o++=*p=='\n'?'\r':*p;
    *o=0; int a=c->size,b=(int)(o-next),from=0; const wchar_t *now=whole_text(c);
    while(from<a && from<b && now[from]==next[from]) from++;
    while(a>from && b>from && now[a-1]==next[b-1]) { a--; b--; }
    if(a>from || b>from) replace_text(c,from,a,next+from,b-from,0);
    free(next);
}
/* Passes one literal, comment or character. */
static int skip_literal(int i,int n) {
    const Code *c=shown_code(); wchar_t k=letter_of(c,i++);
    if(k=='/' && letter_of(c,i)=='/') while(i<n && letter_of(c,i)!='\r') i++;
    else if(k=='/' && letter_of(c,i)=='*') { i++; while(i<n && !(letter_of(c,i)=='*' && letter_of(c,i+1)=='/')) i++; i=min(n,i+2); }
    else if(k=='"' || k=='\'') while(i<n && letter_of(c,i)!='\r') { wchar_t q=letter_of(c,i++); if(q=='\\' && i<n && letter_of(c,i)!='\r') i++; else if(q==k) break; }
    return i;
}
/* Whether the line after this one begins inside a comment. */
static int comment_after(const Code *c,int l,int in) {
    int i=begin_of(c,l),end=end_of(c,l);
    while(i<end) {
        wchar_t k=letter_of(c,i++);
        if(in) { if(k=='*' && i<end && letter_of(c,i)=='/') { in=0; i++; } }
        else if(k=='/' && i<end) { wchar_t m=letter_of(c,i); if(m=='/') return 0; if(m=='*') { in=1; i++; } }
        else if(k=='"' || k=='\'') while(i<end) { wchar_t q=letter_of(c,i++); if(q=='\\') i++; else if(q==k) break; }
    }
    return in;
}
static void follow_comments(Code *c,int through) {
    for(int l=c->staleFrom;l<=through && l+1<c->lines;l++) {
        int in=comment_after(c,l,*inside_of(c,l)); unsigned char *next=inside_of(c,l+1);
        if(l>=c->staleTo && *next==in) { c->staleFrom=INT_MAX; c->staleTo=0; return; }
        *next=(unsigned char)in; c->staleFrom=l+1; c->staleTo=max(c->staleTo,l+1); /* Nothing behind this line is known to fit yet. */
    }
    if(c->staleFrom<INT_MAX && c->staleFrom+1>=c->lines) { c->staleFrom=INT_MAX; c->staleTo=0; }
}
/* Braces of one line, comments and strings left out. Returns how many. */
static int braces_on(Code *c,int l,int *at,int room) {
    int i=begin_of(c,l),end=end_of(c,l),n=0; follow_comments(c,l); int in=*inside_of(c,l);
    while(i<end) {
        wchar_t k=letter_of(c,i);
        if(in) { if(k=='*' && letter_of(c,i+1)=='/') { in=0; i++; } i++; continue; }
        if(k=='/' && letter_of(c,i+1)=='/') break;
        if(k=='/' && letter_of(c,i+1)=='*') { in=1; i+=2; continue; }
        if(k=='"' || k=='\'') { i++; while(i<end) { wchar_t q=letter_of(c,i++); if(q=='\\') i++; else if(q==k) break; } continue; }
        if((k=='{' || k=='}') && n<room) at[n++]=i;
        i++;
    }
    return n;
}
/* The last brace that a line opens and does not close, or -1. */
static int opens_block(Code *c,int l) {
    int at[256],open=-1,depth=0,n=braces_on(c,l,at,256);
    for(int i=n-1;i>=0 && open<0;i--) if(letter_of(c,at[i])=='}') depth++; else if(depth) depth--; else open=at[i];
    return open;
}
static int block_end(Code *c,int open) {
    int at[256],depth=0;
    for(int l=row_of(c,open);l<c->lines;l++) for(int i=0,n=braces_on(c,l,at,256);i<n;i++) if(at[i]>=open) { depth+=letter_of(c,at[i])=='{'?1:-1; if(!depth) return at[i]; }
    return -1;
}
static int block_around(Code *c,int pos) {
    int at[256],depth=0;
    for(int l=row_of(c,pos);l>=0;l--) for(int i=braces_on(c,l,at,256)-1;i>=0;i--) {
        if(at[i]>pos || (at[i]==pos && letter_of(c,pos)=='}')) continue;
        if(letter_of(c,at[i])=='}') depth++; else if(depth) depth--; else if(block_end(c,at[i])>end_of(c,l)) return at[i];
    }
    return -1;
}
static Fold fold_between(Code *c,int open,int close) {
    int last=row_of(c,close),i=close+1,end=end_of(c,last); while(i<end && (letter_of(c,i)==' ' || letter_of(c,i)==';' || letter_of(c,i)==',')) i++;
    int tail=i==end; return (Fold){row_of(c,open),tail?last:last-1,tail};
}
/* 0 folds or opens the block around a place, 1 folds all functions, -1 opens everything. */
static void outline_action(int mode,int pos) {
    Code *c=shown_code(); if(!view) return;
    if(mode<0) c->foldCount=0;
    else if(mode) {
        int depth=0,open=0,at[256]; c->foldCount=0;
        for(int l=0;l<c->lines;l++) for(int i=0,n=braces_on(c,l,at,256);i<n;i++) {
            if(letter_of(c,at[i])=='{') { if(!depth++) open=at[i]; }
            else if(depth && !--depth) { Fold f=fold_between(c,open,at[i]); if(f.last>f.line) add_fold(c,f); }
        }
    } else {
        int l=row_of(c,pos),open=opens_block(c,l),known=fold_at(c,l); if(open<0) open=block_around(c,pos);
        if(known<0 && open<0) { note(L"Place the caret inside a multi-line block"); return; }
        if(known<0) known=fold_at(c,row_of(c,open));
        if(known>=0) drop_fold(c,known);
        else {
            int close=block_end(c,open); Fold f=close<0?(Fold){0}:fold_between(c,open,close);
            if(f.last<=f.line) { note(close<0?L"This block has no closing brace":L"This block is too short to fold"); return; }
            add_fold(c,f); qsort(c->folds,(size_t)c->foldCount,sizeof *c->folds,compare_fold);
        }
    }
    folds_changed(c);
    for(int *p=&c->caret,k=0;k<2;k++,p=&c->anchor) { int l=row_of(c,*p); if(is_hidden(c,l)) *p=end_of(c,c->gaps[gap_before(c,l)].line); }
    if(is_hidden(c,c->top)) { c->top=c->gaps[gap_before(c,c->top)].line; c->topAt=0; }
    ShowWindow(completion,SW_HIDE); SendMessageW(c->w,WM_SIZE,0,0); damage_gutter(); SetFocus(c->w);
    note(c->foldCount?L"Folded    •    Ctrl+Shift+U opens every block":L"Every block is open");
}
