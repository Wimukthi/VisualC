/* The small search bar over the code. Ctrl+Shift+H opens the large one. */
static HWND findBox,replaceBox,findFlags;
enum { FLAG_WIDTH=34 };
static int finding,replacing;
static void place_find(int left,int top) {
    const Slot *s=&uiEditor_search;
    int width=clamp(cw-364,min(150,s->w),s->w);
    place(findBox,left+cw-uiEditorWidth+s->x+s->w-width,top+s->y,width,s->h,finding && view);
    place(replaceBox,left+cw-uiEditorWidth+s->x+s->w-width,top+s->y+s->h+4,width,s->h,finding && replacing && view);
    place(findFlags,left+cw-uiEditorWidth+s->x+s->w-width-3*FLAG_WIDTH-6,top+s->y,3*FLAG_WIDTH,s->h,finding && view);
    if(finding && view) BringWindowToTop(findFlags);
    if(finding && replacing && view) BringWindowToTop(replaceBox);
}
static void close_find(void) {
    if(!finding) return;
    HWND focus=GetFocus();
    finding=replacing=0;
    ShowWindow(findBox,SW_HIDE); ShowWindow(replaceBox,SW_HIDE); ShowWindow(findFlags,SW_HIDE);
    SendMessageW(app->source,EM_HIDESELECTION,TRUE,0);
    if(focus==findBox || focus==replaceBox || view) SetFocus(app->source);
}
/* The selection, when it is a good thing to search for. */
static int picked_text(wchar_t *text) {
    CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    if(r.cpMin<0 || r.cpMax<=r.cpMin || r.cpMax-r.cpMin>=200) return 0;
    TEXTRANGEW tr={r,text}; SendMessageW(app->source,EM_GETTEXTRANGE,0,(LPARAM)&tr);
    return !wcspbrk(text,L"\r\n");
}
static void find_next(int);
/* Three switches beside the search box. Alt+C, Alt+W and Alt+R press them. */
static void flip_flag(int i) {
    int *all[]={&findCase,&findWord,&findRegex}; *all[i]=!*all[i]; InvalidateRect(findFlags,NULL,FALSE);
    static PCWSTR const names[]={L"Match case",L"Whole words only",L"Regular expression"}; wchar_t text[80];
    swprintf_s(text,80,L"%s: %s",names[i],*all[i]?L"on":L"off"); note(text);
}
static LRESULT CALLBACK flags_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data; int cell=clamp(GET_X_LPARAM(lp)/max(1,dip(FLAG_WIDTH)),0,2);
    switch(msg) {
    case WM_NCDESTROY: RemoveWindowSubclass(w,flags_proc,id); break;
    case WM_NCHITTEST: return HTCLIENT;
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: flip_flag(cell); SetFocus(findBox); return 0;
    case WM_MOUSELEAVE: hide_tip(); return 0;
    case WM_MOUSEMOVE: {
        static PCWSTR const tips[]={L"Match case. Name and name are different. Alt+C",L"Whole words only. cat does not find concat. Alt+W",L"Regular expression. \\d+ finds numbers. Alt+R"};
        hover_tip(w,tips[cell],740+cell); return 0;
    }
    case WM_PAINT: {
        static PCWSTR const marks[]={L"Aa",L"W",L".*"}; int on[]={findCase,findWord,findRegex};
        PAINTSTRUCT ps; HDC dc=BeginPaint(w,&ps); RECT r; GetClientRect(w,&r); SelectObject(dc,ui); SetBkMode(dc,TRANSPARENT);
        HBRUSH brush=GetStockObject(DC_BRUSH); SetDCBrushColor(dc,panel); FillRect(dc,&r,brush);
        for(int i=0;i<3;i++) {
            RECT c={dip(i*FLAG_WIDTH),0,dip((i+1)*FLAG_WIDTH-3),r.bottom};
            SetDCBrushColor(dc,on[i]?blue:line); FillRect(dc,&c,brush); InflateRect(&c,-1,-1);
            SetDCBrushColor(dc,on[i]?blend(blue,panel,35):tile); FillRect(dc,&c,brush);
            SetTextColor(dc,on[i]?ink:muted); DrawTextW(dc,marks[i],-1,&c,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX);
        }
        EndPaint(w,&ps); return 0;
    }
    }
    return DefSubclassProc(w,msg,wp,lp);
}
static void quick_find(void) {
    if(!view) switch_view(1);
    revision++; KillTimer(frame,45); ShowWindow(completion,SW_HIDE);
    wchar_t text[202]; if(picked_text(text)) SetWindowTextW(findBox,text);
    finding=1;
    RECT bounds; GetWindowRect(canvas,&bounds); MapWindowPoints(NULL,frame,(POINT *)&bounds,2);
    place_find(logical(bounds.left),logical(bounds.top));
    BringWindowToTop(findBox);
    SetFocus(findBox);
    SendMessageW(findBox,EM_SETSEL,0,-1);
    SendMessageW(app->source,EM_HIDESELECTION,FALSE,0);
    note(L"Find in document    •    Enter next    •    Shift+Enter previous    •    Esc close");
}
/* Reads the search box. Says what is wrong when it cannot be used. */
static int prepare_find(void) {
    wchar_t query[201]; GetWindowTextW(findBox,query,201);
    PCWSTR error=match_prepare(query);
    if(error) note(*error?error:L"Type what you are looking for"); return !error;
}
static void find_next(int reverse) {
    if(!GetWindowTextLengthW(findBox)) { quick_find(); return; }
    if(!prepare_find()) return;
    reveal_code();
    CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    int n=editor_text(),at=0,found,count=0,firstAt=-1,firstEnd=0,pick=-1,pickEnd=0,place=0,wrapped=0;
    /* Every match is counted on the way. */
    while(at<=n && (found=match_next(codeText,n,at))!=0) {
        if(found<0) { note(L"This expression takes too long. Make it more specific."); return; }
        int from=mark[0],to=mark[1],empty=to==from; at=empty?to+1:to;
        if(++count==1) { firstAt=from; firstEnd=to; }
        if(reverse?to<=r.cpMin && !(empty && from==r.cpMin):pick<0 && from>=r.cpMax && !(empty && from==r.cpMax && r.cpMin==r.cpMax)) { pick=from; pickEnd=to; place=count; }
        if(reverse) { firstAt=from; firstEnd=to; }
    }
    if(!count) { note(L"No matches in this document"); return; }
    if(pick<0) { wrapped=1; pick=firstAt; pickEnd=firstEnd; place=reverse?count:1; }
    SendMessageW(app->source,EM_SETSEL,pick,pickEnd);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    SendMessageW(app->source,EM_HIDESELECTION,FALSE,0);
    wchar_t text[140]; swprintf_s(text,140,L"%d of %d%s    •    F3 next    •    Shift+F3 previous    •    Esc close",place,count,wrapped?L"    •    Search wrapped":L""); note(text);
}

static void quick_replace(void) {
    quick_find(); replacing=1;
    RECT bounds; GetWindowRect(canvas,&bounds); MapWindowPoints(NULL,frame,(POINT *)&bounds,2);
    place_find(logical(bounds.left),logical(bounds.top));
    note(L"Replace    •    Tab to the second box    •    Enter replaces and finds next    •    Ctrl+Enter replaces all    •    Esc close");
}
/* Replace the selected match only. The first press finds one. */
static void replace_next(void) {
    wchar_t with[201]; static wchar_t result[CAP];
    if(!prepare_find()) return;
    GetWindowTextW(replaceBox,with,201); reveal_code();
    CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    int n=editor_text();
    if((r.cpMax>r.cpMin || findRegex) && match_next(codeText,n,r.cpMin)>0 && mark[0]==r.cpMin && mark[1]==r.cpMax && match_expand(codeText,with,result,CAP)>=0)
        SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)result);
    find_next(0);
}
/* Build the whole result first. One edit keeps it a single undo step. */
static void replace_all(void) {
    static wchar_t result[CAP]; wchar_t with[201],msg[80];
    if(!prepare_find()) return;
    GetWindowTextW(replaceBox,with,201); reveal_code();
    int n=editor_text(),count=match_replace_all(codeText,n,with,result,CAP),from=0,rows=0;
    if(!count) { note(L"No matches in this document"); return; }
    if(count==-1) { note(L"Nothing replaced. This expression takes too long."); return; }
    int len=count>0?(int)wcslen(result):0;
    /* Line ends take two characters in the saved file. */
    for(int i=0;i<len;i++) rows+=result[i]=='\r';
    if(count<0 || len+rows>=CAP-1) { note(L"Nothing replaced. The result would exceed the source limit."); return; }
    while(from<n && from<len && codeText[from]==result[from]) from++;
    while(n>from && len>from && codeText[n-1]==result[len-1]) { n--; len--; }
    result[len]=0;
    SendMessageW(app->source,EM_SETSEL,from,n);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)(result+from));
    swprintf_s(msg,80,L"Replaced %d matches    •    Ctrl+Z restores them",count); note(msg);
}
