/* A searchable list of every built-in function with its description. */
static wchar_t browserStart[64];
static const struct FunctionHelp *browser_pick(HWND w) {
    int i=(int)SendDlgItemMessageW(w,662,LB_GETCURSEL,0,0);
    LRESULT k=i<0?-1:SendDlgItemMessageW(w,662,LB_GETITEMDATA,(WPARAM)i,0);
    return k<0 || k>=(LRESULT)_countof(functionHelp)?NULL:functionHelp+k;
}
static void with_returns(wchar_t *out,int n,PCWSTR s) {
    size_t at=wcslen(out);
    for(;*s && at+3<(size_t)n;s++) { if(*s=='\n') out[at++]='\r'; out[at++]=*s; }
    out[at]=0;
}
static void browser_show(HWND w) {
    static wchar_t text[4000]; const struct FunctionHelp *f=browser_pick(w);
    *text=0;
    if(f) {
        swprintf_s(text,4000,L"%s\r\n\r\n%s\r\n\r\nSYNTAX\r\n    %s\r\n",f->name,f->help,f->syntax);
        if(*f->params) {
            wchar_t parts[900],*ctx; wcscpy_s(parts,900,f->params); wcscat_s(text,4000,L"\r\nPARAMETERS\r\n");
            for(wchar_t *p=wcstok_s(parts,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx)) { wcscat_s(text,4000,L"    "); wcscat_s(text,4000,p); wcscat_s(text,4000,L"\r\n"); }
        }
        if(*f->returns) { wcscat_s(text,4000,L"\r\nRETURNS\r\n    "); wcscat_s(text,4000,f->returns); wcscat_s(text,4000,L"\r\n"); }
        wcscat_s(text,4000,L"\r\nEXAMPLE\r\n"); with_returns(text,4000,f->example);
        if(*f->see) { wcscat_s(text,4000,L"\r\n\r\nSEE ALSO\r\n    "); wcscat_s(text,4000,f->see); }
        if(wcsncmp(f->name,L"ui_",3)) wcscat_s(text,4000,L"\r\n\r\nNeeds #include \"vc.h\". VisualC adds the line for you.");
    }
    SetDlgItemTextW(w,663,text); EnableWindow(GetDlgItem(w,IDOK),f && view && view!=2); EnableWindow(GetDlgItem(w,664),f!=NULL);
}
static int contains(PCWSTR text,PCWSTR find) { return FindStringOrdinal(FIND_FROMSTART,text,-1,find,-1,TRUE)>=0; }
/* Names come first, then functions whose description mentions the word. */
static void browser_fill(HWND w) {
    wchar_t find[64]; HWND list=GetDlgItem(w,662); GetDlgItemTextW(w,661,find,64);
    SendMessageW(list,WM_SETREDRAW,FALSE,0); SendMessageW(list,LB_RESETCONTENT,0,0);
    for(int pass=0;pass<(*find?2:1);pass++) {
        PCWSTR group=L"";
        for(size_t i=0;i<_countof(functionHelp);i++) {
            const struct FunctionHelp *f=functionHelp+i; int named=!*find || contains(f->name,find); if(!fits_project(f->name)) continue;
            if(pass?named || !(contains(f->help,find) || contains(f->group,find)):!named) continue;
            if(!*find && wcscmp(group,f->group)) { wchar_t head[80]; group=f->group; swprintf_s(head,80,L"—  %s",group); SendMessageW(list,LB_SETITEMDATA,(WPARAM)SendMessageW(list,LB_ADDSTRING,0,(LPARAM)head),-1); }
            SendMessageW(list,LB_SETITEMDATA,(WPARAM)SendMessageW(list,LB_ADDSTRING,0,(LPARAM)f->name),(LPARAM)i);
        }
    }
    int pick=0; if(SendMessageW(list,LB_GETITEMDATA,0,0)<0) pick=1;
    SendMessageW(list,LB_SETCURSEL,(WPARAM)pick,0); SendMessageW(list,WM_SETREDRAW,TRUE,0); InvalidateRect(list,NULL,TRUE); browser_show(w);
}
static void copy_text(HWND w,PCWSTR s) {
    HGLOBAL data=GlobalAlloc(GMEM_MOVEABLE,(2*wcslen(s)+1)*sizeof *s); wchar_t *p=data?GlobalLock(data):NULL;
    if(!p) return;
    *p=0; with_returns(p,(int)(2*wcslen(s)+1),s); GlobalUnlock(data);
    if(OpenClipboard(w)) { EmptyClipboard(); if(SetClipboardData(CF_UNICODETEXT,data)) data=NULL; CloseClipboard(); }
    if(data) GlobalFree(data);
}
/* Puts the call at the caret and selects its parameters. */
static void insert_function(const struct FunctionHelp *f) {
    wchar_t call[200]; PCWSTR open=wcschr(f->syntax,'('); int n=0;
    if(!view || view==2) return;
    reveal_code(); editor_text();
    if(wcsncmp(f->name,L"ui_",3) && hostFile<0 && !functions_included()) { int at=caret(),moved=add_include(); SendMessageW(app->source,EM_SETSEL,at+moved,at+moved); }
    swprintf_s(call,200,L"%s(",f->name); int from=(int)wcslen(call);
    /* Only the names of the required parameters. */
    wchar_t list[200]; wcscpy_s(list,200,open+1); int depth=0;
    for(wchar_t *p=list,*q=list;;p++) { if(*p=='[') depth++; else if(*p==']') { depth--; continue; } if(!depth) *q++=*p; if(!*p) break; }
    wchar_t *ctx; list[wcscspn(list,L")")]=0;
    for(wchar_t *p=wcstok_s(list,L",",&ctx);p;p=wcstok_s(NULL,L",",&ctx)) {
        wchar_t *word=wcsrchr(p,' '); word=word?word+1:p; while(*word=='*') word++;
        if(!*word || !wcscmp(p,L"void") || !wcscmp(word,L"...")) continue;
        if(n++) wcscat_s(call,200,L", ");
        wcscat_s(call,200,word);
    }
    int to=(int)wcslen(call); wcscat_s(call,200,L")");
    int at=caret(); SendMessageW(app->source,EM_SETSEL,at,at); SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)call);
    SendMessageW(app->source,EM_SETSEL,at+from,at+to); SetFocus(app->source);
    wchar_t text[500]; swprintf_s(text,500,L"%s    •    %s",f->syntax,f->help); note(text);
}
static INT_PTR CALLBACK functions_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    static HFONT codeFont; static const struct FunctionHelp *chosen;
    if(msg==WM_COMMAND && dialog_notify(111,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) {
        SendDlgItemMessageW(w,663,EM_SETREADONLY,TRUE,0); SendDlgItemMessageW(w,661,EM_SETLIMITTEXT,60,0);
        SendDlgItemMessageW(w,662,LB_SETITEMHEIGHT,0,dress_dip(w,24));
        dress(w,L"Built-in Functions",L"Ready-made functions for messages, text, numbers, dates, files and controls.");
        codeFont=CreateFontW(-dress_dip(w,15),0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI"); SendDlgItemMessageW(w,663,WM_SETFONT,(WPARAM)codeFont,TRUE);
        SendDlgItemMessageW(w,663,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(dress_dip(w,14),dress_dip(w,10)));
        SendDlgItemMessageW(w,661,EM_SETCUEBANNER,TRUE,(LPARAM)L"date, file, MsgBox…"); browser_fill(w);
        if(*browserStart) { int i=(int)SendDlgItemMessageW(w,662,LB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)browserStart); if(i>=0) { SendDlgItemMessageW(w,662,LB_SETCURSEL,(WPARAM)i,0); browser_show(w); } *browserStart=0; }
        SetFocus(GetDlgItem(w,661)); return FALSE;
    }
    if(msg==WM_DESTROY) { DeleteObject(codeFont); return FALSE; }
    if(msg==WM_COMMAND) {
        int id=LOWORD(wp),code2=HIWORD(wp);
        if(id==661 && code2==EN_CHANGE) { browser_fill(w); return TRUE; }
        if(id==662 && code2==LBN_SELCHANGE) { browser_show(w); return TRUE; }
        if(id==664 && browser_pick(w)) { copy_text(w,browser_pick(w)->example); SetDlgItemTextW(w,664,L"Copied"); return TRUE; }
        if((id==IDOK || (id==662 && code2==LBN_DBLCLK)) && browser_pick(w) && view && view!=2) { chosen=browser_pick(w); EndDialog(w,IDOK); insert_function(chosen); return TRUE; }
        if(id==IDCANCEL) { EndDialog(w,IDCANCEL); return TRUE; }
    }
    return dialog_colors(msg,wp);
}
/* F1 on a built-in function opens its page. */
static int browse_word(void) {
    if(!view || GetFocus()!=app->source) return 0;
    int n=editor_text(),at=clamp(caret(),0,n),end;
    while(at && wordch(codeText[at-1])) at--;
    for(end=at;end<n && wordch(codeText[end]);) end++;
    swprintf_s(browserStart,64,L"%.*s",min(63,end-at),codeText+at);
    if(function_help(browserStart)) return 1;
    *browserStart=0; return 0;
}
