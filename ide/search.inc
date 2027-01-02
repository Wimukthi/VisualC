/* Find and Replace for the whole project. The list follows the typing. All
   positions count one CR per line, as the editor does. */
typedef struct { int file,start,end,line,column; } Hit;
enum { HITS=3000 };
static Hit hits[HITS];
static int hitCount,hitFiles,searchFile;
static wchar_t searchFor[201],searchWith[201];
/* What the last project-wide replacement changed, so it can be taken back. */
typedef struct { int file; wchar_t *before,*after; } Swap;
static Swap *swaps;
static int swapCount;
static wchar_t *bare_text(PCWSTR s) {
    wchar_t *t=malloc((wcslen(s)+1)*sizeof *t),*p=t; if(!t) return NULL;
    for(;*s;s++) if(*s!='\n' || p==t || p[-1]!='\r') *p++=*s=='\n'?'\r':*s;
    *p=0; return t;
}
static wchar_t *file_text(const wchar_t *s) {
    size_t n=1; for(PCWSTR p=s;*p;p++) n+=*p=='\r'?2:1;
    wchar_t *t=n<CAP?malloc(n*sizeof *t):NULL,*q=t; if(!t) return NULL;
    for(;*s;s++) { *q++=*s; if(*s=='\r') *q++='\n'; }
    *q=0; return t;
}
static int searchable(int j) { return j<3*forms+extraCount && (j>=3*forms || j%3); }
static void search_name(int j,wchar_t *out,int n) {
    if(j>=3*forms) wcscpy_s(out,n,extras[j-3*forms].name);
    else if(plain()) page_file(out,n,settings.kind,0,j%3);
    else swprintf_s(out,n,j%3==1?L"Form%d.c":L"Form%d state.h",j/3+1);
}
/* The project file on screen, or -1 in the designer. */
static int file_on_screen(void) { return !view || hostFile>=0?-1:view==3?(extraActive<0?-1:3*forms+extraActive):3*active+view; }
static int set_source(int j,PCWSTR text) {
    wchar_t *copy=_wcsdup(text); if(!copy) return 0;
    int k=j>=3*forms?(j-3*forms==extraActive?2:-1):j/3==active?j%3-1:-1;
    if(j>=3*forms) { free(extras[j-3*forms].text); extras[j-3*forms].text=copy; extraRevision++; }
    else { free(pages[j/3].code[j%3-1]); pages[j/3].code[j%3-1]=copy; }
    if(k<0) return 1;
    /* One edit in an open tab keeps its own undo history. */
    wchar_t *now=bare_text(source[k]),*next=bare_text(text); wcscpy(source[k],text);
    if(now && next && !editorStale[k]) {
        if(editors[k]==app->source) reveal_code();
        int a=(int)wcslen(now),b=(int)wcslen(next),from=0;
        while(from<a && from<b && now[from]==next[from]) from++;
        while(a>from && b>from && now[a-1]==next[b-1]) { a--; b--; }
        next[b]=0; loading++;
        SendMessageW(editors[k],EM_SETSEL,from,a); SendMessageW(editors[k],EM_REPLACESEL,TRUE,(LPARAM)(next+from)); loading--;
    }
    free(now); free(next); return 1;
}
static void after_replace(void) {
    dirty=1; title(); textVersion++; revision++; forget_problems(); needScan=1; regionCount=0;
    if(view) { highlight(); damage_gutter(); nav_soon(); if(options.diagnostics) SetTimer(frame,47,250,NULL); }
}
/* Fills hits[] and returns a message when the search text is wrong. */
static PCWSTR search_files(PCWSTR query) {
    PCWSTR error=match_prepare(query); hitCount=hitFiles=0;
    if(error) return error;
    for(int j=0;j<project_files();j++) {
        if(!searchable(j) || (searchFile>=0 && j!=searchFile)) continue;
        wchar_t *t=bare_text(project_text(j)); if(!t) return L"Out of memory.";
        int n=(int)wcslen(t),at=0,line=1,counted=0,start=0,any=0,r=0;
        while(hitCount<HITS && at<=n && (r=match_next(t,n,at))>0) {
            int from=mark[0],to=mark[1];
            for(;counted<from;counted++) if(t[counted]=='\r') { line++; start=counted+1; }
            hits[hitCount++]=(Hit){j,from,to,line,from-start+1}; any=1;
            at=to>from?to:to+1;
        }
        free(t); hitFiles+=any;
        if(r<0) return L"This expression takes too long. Make it more specific.";
    }
    return NULL;
}
static void drop_swaps(void) {
    for(int i=0;i<swapCount;i++) { free(swaps[i].before); free(swaps[i].after); }
    free(swaps); swaps=NULL; swapCount=0;
}
/* Everything is prepared first, so a failure leaves all files alone. */
static PCWSTR replace_files(PCWSTR query,PCWSTR with,int *count) {
    static wchar_t result[CAP]; PCWSTR error=match_prepare(query); int files=project_files();
    *count=0; if(error) return error;
    drop_swaps(); swaps=calloc((size_t)files,sizeof *swaps); if(!swaps) return L"Out of memory.";
    for(int j=0;j<files && !error;j++) {
        if(!searchable(j) || (searchFile>=0 && j!=searchFile)) continue;
        wchar_t *t=bare_text(project_text(j)); if(!t) { error=L"Out of memory."; break; }
        int n=match_replace_all(t,(int)wcslen(t),with,result,CAP); free(t);
        if(n==-1) error=L"Nothing replaced. The expression takes too long.";
        else if(n==-2) error=L"Nothing replaced. A file would become too long.";
        else if(n) {
            Swap s={j,_wcsdup(project_text(j)),file_text(result)};
            swaps[swapCount++]=s; *count+=n;
            if(!s.before || !s.after) error=L"Nothing replaced. A file would become too long.";
        }
    }
    if(error) { drop_swaps(); *count=0; return error; }
    for(int i=0;i<swapCount;i++) if(!set_source(swaps[i].file,swaps[i].after)) { swapCount=i; error=L"Out of memory. Some files were not changed."; }
    if(swapCount) after_replace();
    return error;
}
static int swaps_valid(void) {
    for(int i=0;i<swapCount;i++) if(swaps[i].file>=project_files() || !searchable(swaps[i].file) || wcscmp(project_text(swaps[i].file),swaps[i].after)) return 0;
    return swapCount;
}
static int undo_replace(void) {
    if(!swaps_valid()) return 0;
    for(int i=0;i<swapCount;i++) if(!set_source(swaps[i].file,swaps[i].before)) return 0;
    drop_swaps(); after_replace(); return 1;
}
static void go_hit(Hit h) {
    if(h.file>=3*forms) open_extra(h.file-3*forms); else goto_page(h.file/3,h.file%3);
    if(!view) return;
    reveal_code(); SendMessageW(app->source,EM_SETSEL,h.start,h.end); SendMessageW(app->source,EM_SCROLLCARET,0,0);
    SendMessageW(app->source,EM_HIDESELECTION,FALSE,0); SetFocus(app->source);
    note(L"F3 next    •    Shift+F3 previous    •    Ctrl+Shift+H  Find and Replace");
}
/* One line of the text around a match, without the indentation. */
static void hit_line(const wchar_t *t,const Hit *h,wchar_t *out,int n) {
    int from=h->start; while(from && t[from-1]!='\r') from--;
    while(t[from]==' ' || t[from]=='\t') from++;
    if(h->start-from>90) from=h->start-60;
    swprintf_s(out,n,L"%.*s",(int)min(150,wcscspn(t+from,L"\r")),t+from);
    for(;*out;out++) if(*out=='\t') *out=' ';
}
static int hitRows[2*HITS],keptCount;
static Hit kept[HITS];
static void keep_list(void) {
    size_t room=(size_t)(hitCount+1)*260,used=0; wchar_t *text=calloc(room,sizeof *text),name[80],row[170],*t=NULL; int shown=-1;
    if(!text || !hitCount) { free(text); return; }
    for(int i=0;i<hitCount;i++) {
        if(hits[i].file!=shown) { free(t); shown=hits[i].file; t=bare_text(project_text(shown)); if(!t) break; }
        search_name(shown,name,80); hit_line(t,hits+i,row,170);
        used+=(size_t)swprintf_s(text+used,room-used,L"%s(%d,%d)    %s\r\n",name,hits[i].line,hits[i].column,row);
    }
    free(t); SetWindowTextW(output,text); free(text); listed=-2; memcpy(kept,hits,sizeof hits); keptCount=hitCount; showlog=1; arrange();
}
static int open_hit_row(int row) {
    if(listed!=-2 || row<0 || row>=keptCount) return 0;
    Hit h=kept[row];
    if(h.file>=project_files() || !searchable(h.file)) return 1;
    go_hit(h); goto_line(h.line); return 1; /* The text may have moved since. */
}
static void search_show(HWND w) {
    HWND list=GetDlgItem(w,677); wchar_t text[300],name[80],row[200],*t=NULL; int shown=-1,rows=0;
    GetDlgItemTextW(w,671,searchFor,201);
    PCWSTR error=search_files(searchFor);
    SendMessageW(list,WM_SETREDRAW,FALSE,0); SendMessageW(list,LB_RESETCONTENT,0,0);
    for(int i=0;!error && i<hitCount;i++) {
        if(hits[i].file!=shown) {
            free(t); shown=hits[i].file; t=bare_text(project_text(shown)); if(!t) break;
            int same=0; while(i+same<hitCount && hits[i+same].file==shown) same++;
            search_name(shown,name,80); swprintf_s(row,200,L"%s    —    %d",name,same);
            SendMessageW(list,LB_ADDSTRING,0,(LPARAM)row); hitRows[rows++]=-1;
        }
        wchar_t part[170]; hit_line(t,hits+i,part,170); swprintf_s(row,200,L"        %d      %s",hits[i].line,part);
        SendMessageW(list,LB_ADDSTRING,0,(LPARAM)row); hitRows[rows++]=i;
    }
    free(t); if(rows) SendMessageW(list,LB_SETCURSEL,1,0);
    SendMessageW(list,WM_SETREDRAW,TRUE,0); InvalidateRect(list,NULL,TRUE);
    if(error) wcscpy_s(text,300,*error?error:L"Type what you are looking for.");
    else if(!hitCount) wcscpy_s(text,300,L"No matches.");
    else swprintf_s(text,300,hitCount==HITS?L"The first %d matches in %d %s":hitCount==1?L"%d match in %d %s":L"%d matches in %d %s",hitCount,hitFiles,hitFiles==1?L"file":L"files");
    SetDlgItemTextW(w,678,text);
    int some=!error && hitCount; EnableWindow(GetDlgItem(w,IDOK),some); EnableWindow(GetDlgItem(w,679),some); EnableWindow(GetDlgItem(w,681),some); EnableWindow(GetDlgItem(w,680),swaps_valid());
}
static void search_result(HWND w,PCWSTR text) { search_show(w); SetDlgItemTextW(w,678,text); }
static INT_PTR CALLBACK search_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    static int here;
    if(msg==WM_COMMAND && dialog_notify(112,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) {
        for(int i=671;i<=672;i++) SendDlgItemMessageW(w,i,EM_SETLIMITTEXT,200,0);
        SendDlgItemMessageW(w,677,LB_SETITEMHEIGHT,0,dress_dip(w,24));
        dress(w,L"Find and Replace",L"Searches all code of the project while you type. Double-click a match to go there.");
        SendDlgItemMessageW(w,672,EM_SETCUEBANNER,TRUE,(LPARAM)L"Leave empty to remove the matches");
        here=file_on_screen(); HWND scope=GetDlgItem(w,676);
        SendMessageW(scope,CB_ADDSTRING,0,(LPARAM)L"All code of the project"); if(here>=0) SendMessageW(scope,CB_ADDSTRING,0,(LPARAM)L"The file on screen");
        SendMessageW(scope,CB_SETCURSEL,here>=0 && searchFile>=0,0); searchFile=here>=0 && searchFile>=0?here:-1;
        CheckDlgButton(w,673,findCase); CheckDlgButton(w,674,findWord); CheckDlgButton(w,675,findRegex);
        SetDlgItemTextW(w,672,searchWith); SetDlgItemTextW(w,671,searchFor); SendDlgItemMessageW(w,671,EM_SETSEL,0,-1);
        KillTimer(w,1); search_show(w); SetFocus(GetDlgItem(w,671)); return FALSE;
    }
    if(msg==WM_TIMER) { KillTimer(w,1); search_show(w); return TRUE; }
    if(msg==WM_COMMAND) {
        int id=LOWORD(wp),event=HIWORD(wp);
        if(id==671 && event==EN_CHANGE) { SetTimer(w,1,120,NULL); return TRUE; }
        if((id>=673 && id<=675) || (id==676 && event==CBN_SELCHANGE)) {
            findCase=IsDlgButtonChecked(w,673)!=0; findWord=IsDlgButtonChecked(w,674)!=0; findRegex=IsDlgButtonChecked(w,675)!=0;
            searchFile=SendDlgItemMessageW(w,676,CB_GETCURSEL,0,0)==1?here:-1; search_show(w); return TRUE;
        }
        if(id==679) {
            KillTimer(w,1); search_show(w); GetDlgItemTextW(w,672,searchWith,201); if(!hitCount) return TRUE;
            wchar_t text[300]; int count;
            if(hitFiles>1) { swprintf_s(text,300,L"Replace the matches in %d files? Undo replace takes it back.",hitFiles); if(vc_message(w,text,L"Find and Replace",MB_YESNO)!=IDYES) return TRUE; }
            PCWSTR error=replace_files(searchFor,searchWith,&count);
            swprintf_s(text,300,count==1?L"Replaced %d match.":L"Replaced %d matches.",count);
            search_result(w,error?error:text); return TRUE;
        }
        if(id==680) { int ok=undo_replace(); search_result(w,ok?L"The replacement was taken back.":L"The files have changed since, so it cannot be taken back."); return TRUE; }
        if(id==681 && hitCount) { KillTimer(w,1); search_show(w); SetWindowTextW(findBox,searchFor); EndDialog(w,IDCANCEL); keep_list(); return TRUE; }
        if(id==IDOK || (id==677 && event==LBN_DBLCLK)) {
            if(KillTimer(w,1)) search_show(w);
            int row=(int)SendDlgItemMessageW(w,677,LB_GETCURSEL,0,0); if(!hitCount || row<0) return TRUE;
            int pick=hitRows[row]<0?hitRows[row+1]:hitRows[row];
            GetDlgItemTextW(w,672,searchWith,201); SetWindowTextW(findBox,searchFor); SetWindowTextW(replaceBox,searchWith);
            EndDialog(w,pick+2); return TRUE;
        }
        if(id==IDCANCEL) { GetDlgItemTextW(w,672,searchWith,201); EndDialog(w,1); return TRUE; }
    }
    return dialog_colors(msg,wp);
}
static INT_PTR show_dialog(int id,DLGPROC proc);
static void find_in_project(void) {
    if(hostFile>=0) { quick_replace(); note(L"Searching the source of VisualC works in one file at a time"); return; }
    if(view) { wchar_t text[201]; if(picked_text(text)) wcscpy(searchFor,text); }
    if(!*searchFor) GetWindowTextW(findBox,searchFor,201);
    if(!store_page()) return;
    int pick=(int)show_dialog(112,search_dialog);
    if(pick>=2 && pick-2<hitCount) go_hit(hits[pick-2]);
}
