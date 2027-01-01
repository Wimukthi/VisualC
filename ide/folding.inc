/* Offsets are Rich Edit UTF-16 positions, including one CR per line.
   The source never gets rewritten when folding. */
typedef struct { int open,close,level,closed; } Region;
static Region regions[4096];
static int regionCount,needScan=1,folded;
static int skip_literal(int i,int n) {
    wchar_t c=codeText[i++];
    if (c=='/' && codeText[i]=='/') {
        while(i<n && codeText[i]!='\r') i++;
    } else if (c=='/' && codeText[i]=='*') {
        i++; while (i<n && !(codeText[i]=='*' && codeText[i+1]=='/')) i++;
        i=min(n,i+2);
    } else if(c=='"' || c=='\'') {
        while(i<n && codeText[i]!='\r') {
            wchar_t q=codeText[i++];
            if (q=='\\' && i<n) i++; else if(q==c) break;
        }
    }
    return i;
}
static int compare_region(const void *a,const void *b) {
    return ((const Region *)a)->open-((const Region *)b)->open;
}
/* Rich Edit numbers display lines after hiding paragraphs. Allocate a source
   line map only while blocks are collapsed. */
static int *lineMap,sourceLines;
static int source_row(int pos,int displayRow) {
    if(!lineMap) return displayRow;
    int lo=0,hi=sourceLines;
    while(lo<hi) {
        int mid=(lo+hi)/2;
        if(lineMap[mid]<=pos) lo=mid+1; else hi=mid;
    }
    return max(0,lo-1);
}
static int breakpoint_row(void) {
    return 1+source_row(caret(),(int)SendMessageW(app->source,EM_EXLINEFROMCHAR,0,caret()));
}
static int build_line_map(void) {
    int n=editor_text();
    sourceLines=1;
    for(int i=0;i<n;i++) if(codeText[i]=='\r') sourceLines++;
    lineMap=malloc(sizeof(int)*sourceLines);
    if(!lineMap) return 0;
    lineMap[0]=0;
    for(int i=0,j=1;i<n;i++) if(codeText[i]=='\r') lineMap[j++]=i+1;
    return 1;
}
static void scan_regions(int n) {
    int stack[512],depth=0,lineAt=0;
    regionCount=needScan=0;
    for(int i=0;i<n;) {
        wchar_t c=codeText[i];
        if(c=='\r') lineAt=i+1;
        if(c=='{') {
            if(depth<(int)_countof(stack)) stack[depth]=i;
            depth++;
        } else if(c=='}' && depth) {
            depth--;
            if(depth<(int)_countof(stack) && stack[depth]<lineAt && regionCount<(int)_countof(regions))
                regions[regionCount++]=(Region){stack[depth],i,depth,0};
        }
        int end=skip_literal(i,n);
        if(end>i+1) for(int j=i;j<end;j++) if(codeText[j]=='\r') lineAt=j+1;
        i=end;
    }
    if(regionCount>1) qsort(regions,regionCount,sizeof *regions,compare_region);
}
static ITextDocument *suspend_format(HWND w) {
    IUnknown *obj=NULL; ITextDocument *td=NULL;
    static const IID iid={0x8cc497c0,0xa1df,0x11ce,{0x80,0x98,0x00,0xaa,0x00,0x47,0xbe,0x5d}};
    if (SendMessageW(w,EM_GETOLEINTERFACE,0,(LPARAM)&obj) && obj) {
        obj->lpVtbl->QueryInterface(obj,&iid,(void **)&td);
        obj->lpVtbl->Release(obj);
    }
    if(td) td->lpVtbl->Undo(td,tomSuspend,NULL);
    return td;
}
static void resume_format(ITextDocument *td) {
    if(td) { td->lpVtbl->Undo(td,tomResume,NULL); td->lpVtbl->Release(td); }
}
static void hide_span(HWND w,int from,int to,int hide) {
    CHARFORMAT2W fmt={0}; fmt.cbSize=sizeof fmt; fmt.dwMask=CFM_HIDDEN;
    fmt.dwEffects=hide?CFE_HIDDEN:0;
    SendMessageW(w,EM_SETSEL,from,to);
    SendMessageW(w,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&fmt);
}
static void apply_folds(void) {
    HWND w=app->source;
    CHARRANGE sel; POINT scroll={0};
    loading++;
    SendMessageW(w,EM_EXGETSEL,0,(LPARAM)&sel);
    SendMessageW(w,EM_GETSCROLLPOS,0,(LPARAM)&scroll);
    ITextDocument *td=suspend_format(w);
    SendMessageW(w,WM_SETREDRAW,FALSE,0);
    if(folded) hide_span(w,0,-1,0);
    folded=0;
    for(int i=0;i<regionCount;i++) {
        Region *r=regions+i;
        if(!r->closed) continue;
        if(!lineMap && !build_line_map()) { r->closed=0; continue; }
        hide_span(w,r->open+1,r->close,1); folded++;
        if(sel.cpMax>r->open && sel.cpMax<=r->close) sel.cpMin=sel.cpMax=r->open;
    }
    if(!folded) { free(lineMap); lineMap=NULL; }
    SendMessageW(w,EM_EXSETSEL,0,(LPARAM)&sel);
    SendMessageW(w,EM_SETSCROLLPOS,0,(LPARAM)&scroll);
    SendMessageW(w,WM_SETREDRAW,TRUE,0);
    resume_format(td);
    loading--;
    InvalidateRect(w,NULL,FALSE); InvalidateRect(canvas,NULL,FALSE);
}
static void reveal_code(void) {
    if(!folded) return;
    for(int i=0;i<regionCount;i++) regions[i].closed=0;
    apply_folds();
}
static void outline_action(int mode,int pos) {
    if(!view) return;
    if(needScan) scan_regions(editor_text());
    int pick=-1;
    for(int i=0;i<regionCount;i++) {
        Region *r=regions+i;
        if(mode==0 && r->open<=pos && pos<=r->close) pick=i;
        if(mode) r->closed=mode>0 && !r->level;
    }
    if(!mode) {
        if(pick<0) { note(L"Place the caret inside a multi-line block"); return; }
        regions[pick].closed=!regions[pick].closed;
    }
    ShowWindow(completion,SW_HIDE); apply_folds(); SetFocus(app->source);
    note(folded?L"Collapsed blocks   •   Ctrl+Shift+U expands all   •   Editing expands the source":L"Source expanded");
}
static int fold_at_line(int start,int end) {
    int lo=0,hi=regionCount;
    while(lo<hi) {
        int mid=(lo+hi)/2;
        if(regions[mid].open<start) lo=mid+1; else hi=mid;
    }
    return lo<regionCount && regions[lo].open<end?lo:-1;
}
