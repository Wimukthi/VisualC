/* Help → Learn C. A window beside the editor leads through small projects.
   Lessons\lessons.txt describes them: a # starts a lesson and names its
   project, ## a step, ? what the code must contain, ?! what it must not,
   ! a hint, and - and + the lines to replace for Show me. */
enum { LESSONS_MOST=20, STEPS_MOST=8 };
typedef struct { wchar_t *title,*text,*hint,*fix; wchar_t *need[4]; int needs,run; } LessonStep;
typedef struct { wchar_t *title,*file,*text; LessonStep steps[STEPS_MOST]; int count; } Lesson;
static Lesson lessons[LESSONS_MOST];
static int lessonCount,lessonAt,stepAt,stepDone;
static DWORD lessonsDone;
static wchar_t *lessonFile;
static HWND lessonWindow;
static int load_lessons(void) {
    if(lessonCount) return 1;
    static wchar_t text[CAP]; if(!read_file(L"Lessons\\lessons.txt",text)) return 0;
    wchar_t *in=text,*out=text; for(;*in;in++) if(*in!='\r') *out++=*in;
    *out=0; lessonFile=_wcsdup(text); if(!lessonFile) return 0;
    Lesson *l=NULL; LessonStep *s=NULL; wchar_t **grow=NULL;
    for(wchar_t *p=lessonFile,*next;p && *p;p=next) {
        next=wcschr(p,'\n'); if(next) *next++=0;
        if(p[0]=='#' && p[1]==' ' && lessonCount<LESSONS_MOST) {
            l=lessons+lessonCount++; s=NULL; l->title=p+2; wchar_t *bar=wcsstr(p,L" | "); if(!bar) return 0;
            *bar=0; l->file=bar+3; grow=&l->text;
        } else if(l && p[0]=='#' && p[1]=='#' && l->count<STEPS_MOST) { s=l->steps+l->count++; s->title=p+3; grow=&s->text; }
        else if(s && p[0]=='?') { if(!wcscmp(p,L"?run")) s->run=1; else if(s->needs<4) s->need[s->needs++]=p+1; }
        else if(s && p[0]=='!' && p[1]==' ') s->hint=p+2;
        else if(s && (p[0]=='-' || p[0]=='+') && p[1]==' ') { if(!s->fix) s->fix=p; else p[-1]='\n'; }
        else if(grow) { if(!*grow) *grow=p; else if(!s || (!s->needs && !s->run)) p[-1]='\n'; }
    }
    return lessonCount>0;
}
/* Code without spaces and comments, so the layout does not matter. */
static void squeeze(wchar_t *out,PCWSTR in) {
    for(;*in;) {
        if(in[0]=='/' && in[1]=='/') { while(*in && *in!='\r' && *in!='\n') in++; continue; }
        if(in[0]=='/' && in[1]=='*') { PCWSTR end=wcsstr(in+2,L"*/"); in=end?end+2:in+wcslen(in); continue; }
        if(*in=='"' || *in=='\'') {
            wchar_t q=*in; do { if(*in=='\\' && in[1]) { if(!iswspace(*in)) *out++=*in; in++; } if(!iswspace(*in)) *out++=*in; in++; } while(*in && *in!=q && *in!='\r' && *in!='\n');
            if(*in==q) *out++=*in++;
            continue;
        }
        if(!iswspace(*in)) *out++=*in;
        in++;
    }
    *out=0;
}
/* A star in a pattern stands for anything in between. */
static int has_pattern(PCWSTR code_,PCWSTR need) {
    wchar_t part[300]; wcscpy_s(part,300,need); wchar_t *q=part; for(PCWSTR p=need;*p;p++) if(!iswspace(*p)) *q++=*p;
    *q=0; wchar_t *ctx; PCWSTR at=code_;
    for(wchar_t *p=wcstok_s(part,L"*",&ctx);p;p=wcstok_s(NULL,L"*",&ctx)) { at=wcsstr(at,p); if(!at) return 0; at+=wcslen(p); }
    return 1;
}
static int step_solved(const LessonStep *s) {
    if(s->run) return lessonRan;
    capture_source(); wchar_t *code_=malloc((wcslen(source[0])+1)*sizeof *code_); int ok=code_!=NULL; if(ok) squeeze(code_,source[0]);
    for(int i=0;i<s->needs && ok;i++) {
        /* Pointers are written with a star, which a pattern cannot tell apart. */
        int not=s->need[i][0]=='!',found=has_pattern(code_,s->need[i]+not); if(found==not) ok=0;
    }
    free(code_); return ok;
}
static void lesson_say(PCWSTR text,int good) {
    SetPropW(GetDlgItem(lessonWindow,804),L"VCGood",(HANDLE)(INT_PTR)good);
    SetDlgItemTextW(lessonWindow,804,text); InvalidateRect(GetDlgItem(lessonWindow,804),NULL,TRUE);
}
static void show_step(void) {
    static wchar_t text[4000]; const Lesson *l=lessons+lessonAt; const LessonStep *s=l->steps+stepAt; wchar_t head[200];
    swprintf_s(head,200,L"Step %d of %d:  %s",stepAt+1,l->count,s->title); SetDlgItemTextW(lessonWindow,802,head);
    *text=0; wchar_t raw[3000]; swprintf_s(raw,3000,L"%s%s%s",stepAt?L"":l->text,stepAt?L"":L"\n\n",s->text?s->text:L"");
    size_t n=wcslen(raw); while(n && raw[n-1]=='\n') raw[--n]=0;
    with_returns(text,4000,raw); SetDlgItemTextW(lessonWindow,803,text); SendDlgItemMessageW(lessonWindow,803,EM_SETSEL,0,0);
    stepDone=0; lesson_say(L"",0); SetDlgItemTextW(lessonWindow,IDOK,L"Check"); SetDlgItemTextW(lessonWindow,805,s->run?L"Start it":L"Show me");
}
static void name_lessons(void) {
    HWND list=GetDlgItem(lessonWindow,801); SendMessageW(list,CB_RESETCONTENT,0,0);
    for(int i=0;i<lessonCount;i++) { wchar_t s[120]; swprintf_s(s,120,L"%d.  %s%s",i+1,lessons[i].title,lessonsDone>>i&1?L"   ✓":L""); SendMessageW(list,CB_ADDSTRING,0,(LPARAM)s); }
    SendMessageW(list,CB_SETCURSEL,(WPARAM)lessonAt,0);
}
/* The project of a lesson opens as a new one, so the original stays. */
static int open_lesson(int i) {
    wchar_t base[MAX_PATH],name[100]; if(i<0 || i>=lessonCount || !can_close(app)) return 0;
    swprintf_s(name,100,L"Lessons\\%s.visualc",lessons[i].file); GetFullPathNameW(name,MAX_PATH,base,NULL);
    dirty=0; load_project(base); if(_wcsicmp(path,base)) return 0;
    *path=0; remember_disk(NULL); title(); lessonAt=i; stepAt=0; lessonRan=0; switch_view(1);
    SendMessageW(app->source,EM_SETSEL,0,0); SetTimer(frame,47,200,NULL); return 1;
}
/* Exchanges the - lines of the step for the + lines. */
static int show_solution(void) {
    static wchar_t old[2000],new_[3000]; wchar_t *o=old,*n=new_; const LessonStep *s=lessons[lessonAt].steps+stepAt; int changed_=0;
    if(!s->fix) return 0;
    switch_view(1);
    for(PCWSTR p=s->fix;;) {
        PCWSTR end=p?p+wcscspn(p,L"\n"):NULL; int plus=p && *p=='+';
        if(!p || (!plus && n!=new_)) {
            while(o>old && o[-1]=='\r') o--;
            while(n>new_ && n[-1]=='\r') n--;
            *o=*n=0; editor_text(); wchar_t *at=wcsstr(codeText,old); if(!at) return changed_;
            int from=(int)(at-codeText); SendMessageW(app->source,EM_SETSEL,from,from+(int)(o-old)); SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)new_);
            SendMessageW(app->source,EM_SCROLLCARET,0,0); changed_=1; o=old; n=new_; if(!p) break;
        }
        wchar_t **to=plus?&n:&o; for(PCWSTR c=p+2;c<end;c++) *(*to)++=*c;
        *(*to)++='\r'; p=*end?end+1:NULL;
    }
    return 1;
}
static void check_step(void) {
    const Lesson *l=lessons+lessonAt; const LessonStep *s=l->steps+stepAt; wchar_t text[400];
    if(stepDone) {
        if(stepAt+1<l->count) { stepAt++; show_step(); return; }
        if(lessonAt+1<lessonCount) { if(open_lesson(lessonAt+1)) { name_lessons(); show_step(); } return; }
        DestroyWindow(lessonWindow); return;
    }
    if(!step_solved(s)) { swprintf_s(text,400,L"Not yet.  %s",s->hint?s->hint:L""); lesson_say(text,0); return; }
    if(problemStamp==textVersion) for(int i=0;i<problems_here();i++) if(problems[i].error) {
        swprintf_s(text,400,L"Almost. C does not understand line %d yet. Rest the pointer on it to read why.",problems[i].line); lesson_say(text,0); return; }
    stepDone=1; int last=stepAt+1==l->count;
    if(last) { lessonsDone|=1u<<lessonAt; RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\VisualC\\Options",L"lessons",REG_DWORD,&lessonsDone,sizeof lessonsDone); name_lessons(); }
    static const PCWSTR praise[]={L"Well done!",L"That works!",L"Exactly!",L"Great!"};
    swprintf_s(text,400,L"%s  %s",praise[(lessonAt+stepAt)%4],last?lessonAt+1<lessonCount?L"This lesson is finished. Play with the program, or go on.":L"You finished every lesson. Now make something of your own: File → New Project.":s->run?L"":L"Press F5 to see it.");
    lesson_say(text,1); SetDlgItemTextW(lessonWindow,IDOK,!last?L"Next step":lessonAt+1<lessonCount?L"Next lesson":L"Finish");
}
static INT_PTR CALLBACK lesson_dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    static HFONT large,words;
    if(msg==WM_COMMAND && dialog_notify(114,wp,lp)) return TRUE;
    if(msg==WM_INITDIALOG) {
        lessonWindow=w; SendDlgItemMessageW(w,803,EM_SETREADONLY,TRUE,0);
        dress(w,L"Learn C",L"Small projects, step by step. No experience needed."); large=dress_font(w,18,600); words=dress_font(w,16,400);
        SendDlgItemMessageW(w,802,WM_SETFONT,(WPARAM)large,TRUE); SendDlgItemMessageW(w,803,WM_SETFONT,(WPARAM)words,TRUE);
        SendDlgItemMessageW(w,803,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(dress_dip(w,12),dress_dip(w,10)));
        name_lessons(); show_step(); return TRUE;
    }
    if(msg==WM_CTLCOLORSTATIC && GetDlgCtrlID((HWND)lp)==804 && GetPropW((HWND)lp,L"VCGood")) {
        SetTextColor((HDC)wp,GetRValue(panel)<128?RGB(63,218,178):RGB(0,123,96)); SetBkColor((HDC)wp,panel); SetDCBrushColor((HDC)wp,panel); return (INT_PTR)GetStockObject(DC_BRUSH);
    }
    if(msg==WM_DESTROY) { DeleteObject(large); DeleteObject(words); lessonWindow=NULL; return FALSE; }
    if(msg==WM_COMMAND) {
        int id=LOWORD(wp),code_=HIWORD(wp);
        if(id==801 && code_==CBN_SELCHANGE) { int i=(int)SendDlgItemMessageW(w,801,CB_GETCURSEL,0,0); if(i!=lessonAt && open_lesson(i)) show_step(); else SendDlgItemMessageW(w,801,CB_SETCURSEL,(WPARAM)lessonAt,0); return TRUE; }
        if(id==805) {
            if(lessons[lessonAt].steps[stepAt].run) command(RUN);
            else if(show_solution()) { lesson_say(L"This is one way to do it. Read it once more, then press F5.",1); SetFocus(app->source); }
            else lesson_say(L"The code has changed too much for that. Choose the lesson again to start over.",0);
            return TRUE;
        }
        if(id==IDOK) { check_step(); return TRUE; }
        if(id==IDCANCEL) { DestroyWindow(w); return TRUE; }
    }
    return dialog_colors(msg,wp);
}
static void open_lessons(void) {
    if(lessonWindow) { SetForegroundWindow(lessonWindow); return; }
    if(!load_lessons()) { note(L"The lessons are missing. Install VisualC again to get them back."); return; }
    DWORD size=sizeof lessonsDone; RegGetValueW(HKEY_CURRENT_USER,L"Software\\VisualC\\Options",L"lessons",RRF_RT_REG_DWORD,NULL,&lessonsDone,&size);
    int next=0; while(next<lessonCount-1 && lessonsDone>>next&1) next++;
    if(!open_lesson(next)) return;
    HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(114),frame,lesson_dialog); if(!w) return;
    /* Beside the code when there is room, otherwise over the panels on the right. */
    RECT f,r; GetWindowRect(frame,&f); GetWindowRect(w,&r); MONITORINFO screen={sizeof screen}; GetMonitorInfoW(MonitorFromWindow(frame,MONITOR_DEFAULTTONEAREST),&screen);
    int wide=r.right-r.left,high=r.bottom-r.top,x=min(f.right-dip(8),screen.rcWork.right-wide),y=min(f.top+dip(70),screen.rcWork.bottom-high);
    SetWindowPos(w,NULL,max(x,screen.rcWork.left),max(y,screen.rcWork.top),0,0,SWP_NOSIZE|SWP_NOZORDER); ShowWindow(w,SW_SHOW);
    note(L"Follow the steps in the window on the right    •    F5 starts your program");
}
/* Tab, Enter and Escape belong to the lesson window while it has the focus. */
static int lesson_key(MSG *m) {
    if(!lessonWindow || (m->hwnd!=lessonWindow && !IsChild(lessonWindow,m->hwnd))) return 0;
    if(m->message==WM_KEYDOWN && m->wParam==VK_F5) { command(RUN); return 1; }
    return IsDialogMessageW(lessonWindow,m);
}
