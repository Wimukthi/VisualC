/* The small search bar over the code. Ctrl+Shift+H opens the large one. */
static HWND findBox,replaceBox,findFlags;
enum { FLAG_WIDTH=34 };
static int replacing;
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
    if(focus==findBox || focus==replaceBox || view) SetFocus(app->source);
}
/* The selection, when it is a good thing to search for. */
static int picked_text(wchar_t *text) {
    CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    if(r.cpMin<0 || r.cpMax<=r.cpMin || r.cpMax-r.cpMin>=200) return 0;
    copy_text(shown_code(),r.cpMin,r.cpMax,text);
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
   
    CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    /* Look from the caret first. Counting follows and stops when it takes long. */
    PCWSTR t=codeText; int n=editor_text(),found=0,pick=-1,pickEnd=0,count=0,place=0,wrapped=0; ULONGLONG began=GetTickCount64();
    for(int pass=0;pass<2 && pick<0;pass++) {
        wrapped=pass;
        if(!reverse) {
            int from=pass?0:r.cpMax; found=match_next(t,n,from);
            if(found>0 && !pass && mark[0]==mark[1] && mark[0]==r.cpMax && r.cpMin==r.cpMax) found=match_next(t,n,from+1);
            if(found>0) { pick=mark[0]; pickEnd=mark[1]; }
        } else for(int high=pass?n:r.cpMin-1,limit=pass?n:r.cpMin;high>=0 && pick<0;high-=65536) {
            /* Backwards in blocks. The last match of a block is the nearest. */
            for(int at=max(0,high-65535);(found=match_between(t,n,at,high))>0;at=max(mark[1],mark[0]+1)) if(mark[1]<=limit) { pick=mark[0]; pickEnd=mark[1]; }
            if(found<0) break;
        }
        if(found<0) { note(L"This expression takes too long. Make it more specific."); return; }
    }
    if(pick<0) { note(L"No matches in this document"); return; }
    int at=0; for(;at<=n && GetTickCount64()-began<250;) {
        int last=min(n,at+500000); found=match_between(t,n,at,last); if(found<0) break;
        if(!found) { at=last+1; continue; }
        count++; if(mark[0]<=pick) place=count; at=max(mark[1],mark[0]+1);
    }
    SendMessageW(app->source,EM_SETSEL,pick,pickEnd);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    wchar_t text[160],sum[50]=L"Found"; if(at>n) swprintf_s(sum,50,L"%d of %d",place,count);
    swprintf_s(text,160,L"%s%s    •    F3 next    •    Shift+F3 previous    •    Esc close",sum,wrapped?L"    •    Search wrapped":L""); note(text);
}

static void quick_replace(void) {
    quick_find(); replacing=1;
    RECT bounds; GetWindowRect(canvas,&bounds); MapWindowPoints(NULL,frame,(POINT *)&bounds,2);
    place_find(logical(bounds.left),logical(bounds.top));
    note(L"Replace    •    Tab to the second box    •    Enter replaces and finds next    •    Ctrl+Enter replaces all    •    Esc close");
}
/* Replace the selected match only. The first press finds one. */
static void replace_next(void) {
    wchar_t with[201]; static wchar_t result[20000];
    if(!prepare_find()) return;
    GetWindowTextW(replaceBox,with,201);
    CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    int n=editor_text();
    if((r.cpMax>r.cpMin || findRegex) && match_next(codeText,n,r.cpMin)>0 && mark[0]==r.cpMin && mark[1]==r.cpMax && match_expand(codeText,with,result,20000)>=0)
        SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)result);
    find_next(0);
}
/* Build the whole result first. One edit keeps it a single undo step. */
static void replace_all(void) {
    wchar_t with[201],msg[80];
    if(!prepare_find()) return;
    GetWindowTextW(replaceBox,with,201);
    const wchar_t *t=codeText; int n=editor_text(),count,len,from=0; wchar_t *result=match_replace_all(t,n,with,&count,&len);
    if(!result) { note(count==-1?L"Nothing replaced. This expression takes too long.":L"Nothing replaced. There is not enough memory."); return; }
    if(!count) { free(result); note(L"No matches in this document"); return; }
    while(from<n && from<len && t[from]==result[from]) from++;
    while(n>from && len>from && t[n-1]==result[len-1]) { n--; len--; }
    replace_text(shown_code(),from,n,result+from,len-from,0); free(result);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    swprintf_s(msg,80,L"Replaced %d matches    •    Ctrl+Z restores them",count); note(msg);
}
