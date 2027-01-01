/* Search Rich Edit directly. No separate copy of the document or search thread. */
static HWND findBox,replaceBox;
static int finding,replacing;
static void place_find(int left,int top) {
    const Slot *s=&uiEditor_search;
    int width=clamp(cw-364,min(150,s->w),s->w);
    place(findBox,left+cw-uiEditorWidth+s->x+s->w-width,top+s->y,width,s->h,finding && view);
    place(replaceBox,left+cw-uiEditorWidth+s->x+s->w-width,top+s->y+s->h+4,width,s->h,finding && replacing && view);
    if(finding && replacing && view) BringWindowToTop(replaceBox);
}
static void close_find(void) {
    if(!finding) return;
    HWND focus=GetFocus();
    finding=replacing=0;
    ShowWindow(findBox,SW_HIDE); ShowWindow(replaceBox,SW_HIDE);
    SendMessageW(app->source,EM_HIDESELECTION,TRUE,0);
    if(focus==findBox || focus==replaceBox || view) SetFocus(app->source);
}
static void quick_find(void) {
    if(!view) switch_view(1);
    revision++; KillTimer(frame,45); ShowWindow(completion,SW_HIDE);
    CHARRANGE r;
    SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    if(r.cpMin>=0 && r.cpMax>r.cpMin && r.cpMax-r.cpMin<200) {
        wchar_t text[202];
        TEXTRANGEW tr={r,text};
        SendMessageW(app->source,EM_GETTEXTRANGE,0,(LPARAM)&tr);
        if(!wcspbrk(text,L"\r\n")) SetWindowTextW(findBox,text);
    }
    finding=1;
    RECT bounds; GetWindowRect(canvas,&bounds); MapWindowPoints(NULL,frame,(POINT *)&bounds,2);
    place_find(logical(bounds.left),logical(bounds.top));
    BringWindowToTop(findBox);
    SetFocus(findBox);
    SendMessageW(findBox,EM_SETSEL,0,-1);
    SendMessageW(app->source,EM_HIDESELECTION,FALSE,0);
    note(L"Find in document    •    Enter next    •    Shift+Enter previous    •    Esc close");
}
static void find_next(int reverse) {
    wchar_t query[201];
    if(!GetWindowTextW(findBox,query,201)) { quick_find(); return; }
    reveal_code();
    CHARRANGE r;
    SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    FINDTEXTEXW search={{reverse?r.cpMin:r.cpMax,reverse?0:-1},query,{0,0}};
    int wrapped=0;
    if(SendMessageW(app->source,EM_FINDTEXTEXW,reverse?0:FR_DOWN,(LPARAM)&search)<0) {
        wrapped=1;
        search.chrg.cpMin=reverse?(LONG)SendMessageW(app->source,WM_GETTEXTLENGTH,0,0):0;
        if(SendMessageW(app->source,EM_FINDTEXTEXW,reverse?0:FR_DOWN,(LPARAM)&search)<0) {
            note(L"No matches in this document"); return;
        }
    }
    SendMessageW(app->source,EM_EXSETSEL,0,(LPARAM)&search.chrgText);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    SendMessageW(app->source,EM_HIDESELECTION,FALSE,0);
    note(wrapped?L"Search wrapped    •    F3 next    •    Shift+F3 previous":L"F3 next    •    Shift+F3 previous    •    Esc close");
}

static void quick_replace(void) {
    quick_find(); replacing=1;
    RECT bounds; GetWindowRect(canvas,&bounds); MapWindowPoints(NULL,frame,(POINT *)&bounds,2);
    place_find(logical(bounds.left),logical(bounds.top));
    note(L"Replace    •    Tab to the second box    •    Enter replaces and finds next    •    Ctrl+Enter replaces all    •    Esc close");
}
/* Replace the selected match only. The first press finds one. */
static void replace_next(void) {
    wchar_t query[201],text[202],with[201];
    CHARRANGE r;
    if(!GetWindowTextW(findBox,query,201)) return;
    GetWindowTextW(replaceBox,with,201);
    SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    if(r.cpMax-r.cpMin==(LONG)wcslen(query)) {
        TEXTRANGEW tr={r,text};
        SendMessageW(app->source,EM_GETTEXTRANGE,0,(LPARAM)&tr);
        if(!_wcsicmp(text,query)) SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)with);
    }
    find_next(0);
}
/* Build the whole result first. One edit keeps it a single undo step. */
static void replace_all(void) {
    static wchar_t result[CAP];
    wchar_t query[201],with[201],msg[80];
    int q=GetWindowTextW(findBox,query,201),w=GetWindowTextW(replaceBox,with,201);
    if(!q) return;
    reveal_code();
    int n=editor_text(),from=-1,to=0,len=0,count=0;
    for(int i=0;i<n;) {
        if(i+q<=n && !_wcsnicmp(codeText+i,query,q)) {
            if(from<0) from=i;
            else {
                if(len+i-to>=CAP-1) goto full;
                wmemcpy(result+len,codeText+to,i-to); len+=i-to;
            }
            if(len+w>=CAP-1) goto full;
            wmemcpy(result+len,with,w); len+=w;
            i+=q; to=i; count++;
        } else i++;
    }
    if(!count) { note(L"No matches in this document"); return; }
    /* Line ends take two characters in the saved file. */
    int rows=(int)SendMessageW(app->source,EM_GETLINECOUNT,0,0);
    if(from+len+n-to+rows>=CAP-1) goto full;
    result[len]=0;
    SendMessageW(app->source,EM_SETSEL,from,to);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)result);
    swprintf_s(msg,80,L"Replaced %d matches    •    Ctrl+Z restores them",count); note(msg);
    return;
full:
    note(L"Nothing replaced. The result would exceed the source limit.");
}
