/* Search Rich Edit directly. No separate copy of the document or search thread. */
static HWND findBox;
static int finding;
static void place_find(int left,int top) {
    const Slot *s=&uiEditor_search;
    int width=clamp(cw-364,min(150,s->w),s->w);
    place(findBox,left+cw-uiEditorWidth+s->x+s->w-width,top+s->y,width,s->h,finding && view);
}
static void close_find(void) {
    if(!finding) return;
    finding=0;
    ShowWindow(findBox,SW_HIDE);
    SendMessageW(app->source,EM_HIDESELECTION,TRUE,0);
    if(GetFocus()==findBox || view) SetFocus(app->source);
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
