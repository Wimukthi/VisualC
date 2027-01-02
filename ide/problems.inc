/* Mistakes found while typing. The analysis service reports each one with
   its place, so the editor underlines it, explains it under the pointer and
   repairs it with Ctrl+. when the compiler knows how. */
static Problem problems[PROBLEMS];
static int problemCount,problemPage=-1,problemView,problemStamp,safetyStamp,listRow[PROBLEMS*3+4],priorLength;
static const struct { PCWSTR find,help; } explanations[]={
#define EXPLAIN(find,help) {VC_WIDEN(find),VC_WIDEN(help)},
#include "errors.def"
};
static PCWSTR explain(PCWSTR message) {
    if(options.explain) for(size_t i=0;i<_countof(explanations);i++) if(wcsstr(message,explanations[i].find)) return explanations[i].help;
    return NULL;
}
static PCWSTR safety_help(int number);
static PCWSTR explain_problem(const Problem *p) {
    return p->safety?(options.explain?safety_help(p->safety):NULL):explain(p->text);
}
static int problems_here(void) { return view && problemPage==active && problemView==view?problemCount:0; }
static void forget_problems(void) {
    problemCount=0; problemPage=-1;
    GETTEXTLENGTHEX g={GTL_DEFAULT,1200}; priorLength=app && app->source?(int)SendMessageW(app->source,EM_GETTEXTLENGTHEX,(WPARAM)&g,0):0;
}
/* Typing moves everything behind the caret. Marks that were touched go. */
static void shift_problems(void) {
    GETTEXTLENGTHEX g={GTL_DEFAULT,1200};
    int length=(int)SendMessageW(app->source,EM_GETTEXTLENGTHEX,(WPARAM)&g,0),delta=length-priorLength,at=caret(),from=delta>0?at-delta:at,kept=0;
    priorLength=length;
    for(int i=0;i<problemCount;i++) {
        Problem p=problems[i]; int removed=delta<0?-delta:0;
        if(p.start>=from+removed) { p.start+=delta; p.end+=delta; p.fixStart+=delta; p.fixEnd+=delta; }
        else if(p.end>=from) continue;
        problems[kept++]=p;
    }
    problemCount=kept;
}
static int problem_on(int row) {
    int worst=0;
    for(int i=0;i<problems_here();i++) if(problems[i].line==row) worst=max(worst,problems[i].error?2:1);
    return worst;
}
static void mark_problems(int from,int through) {
    for(int i=0;i<problems_here();i++) if(problems[i].start<through && problems[i].end>from)
        underline_range(problems[i].start,problems[i].end,CFU_UNDERLINEWAVE,problems[i].error?6:4);
}
/* The built-in functions have their own include line. */
static int functions_included(void) {
    return wcsstr(view==1?codeText:source[0],L"\"vc.h\"")!=NULL;
}
static int include_place(void) {
    PCWSTR at=wcsstr(codeText,L"#include \"Main.ui.h\"");
    if(!at) at=wcsstr(codeText,L"#include \"ui.h\"");
    if(!at) at=wcsstr(codeText,L"#include \"Main.h\"");
    if(!at || !(at=wcschr(at,'\r'))) return 0;
    return (int)(at-codeText)+1;
}
static int add_include(void) {
    static const wchar_t text[]=L"#include \"vc.h\"\r";
    int n=editor_text(),at=min(include_place(),n);
    SendMessageW(app->source,EM_SETSEL,at,at);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)text);
    return (int)wcslen(text);
}
static int missing_include(const Problem *p) {
    static PCWSTR const starts[]={L"call to undeclared function '",L"use of undeclared identifier '",L"unknown type name '"};
    if(view==2 || functions_included()) return 0;
    for(size_t i=0;i<_countof(starts);i++) {
        PCWSTR at=wcsstr(p->text,starts[i]);
        if(!at) continue;
        wchar_t name[64]; at+=wcslen(starts[i]);
        swprintf_s(name,64,L"%.*s",(int)min(63,wcscspn(at,L"'")),at);
        const struct FunctionHelp *f=function_help(name);
        return (f && wcsncmp(name,L"ui_",3)) || !wcsncmp(name,L"vc",2) || !wcscmp(name,L"String") || !wcscmp(name,L"Date") || !wcscmp(name,L"True") || !wcscmp(name,L"False");
    }
    return 0;
}
/* What Ctrl+. would do, in words. */
static int fix_words(const Problem *p,wchar_t *out,int n) {
    wchar_t shown[90];
    if(missing_include(p)) { wcscpy_s(out,n,L"Add #include \"vc.h\""); return 1; }
    if(!p->fixable) return 0;
    swprintf_s(shown,90,L"%.60s",p->fix);
    for(wchar_t *c=shown;*c;c++) if(*c=='\n' || *c=='\r') *c=' ';
    if(!*p->fix) wcscpy_s(out,n,L"Remove this part");
    else swprintf_s(out,n,p->fixStart==p->fixEnd?L"Insert  %s":L"Change it to  %s",shown);
    return 1;
}
static void problem_words(const Problem *p,wchar_t *out,int n) {
    wchar_t fix[140]; PCWSTR help=explain_problem(p);
    swprintf_s(out,n,L"%s:  %s%s%s",p->error?L"Error":p->safety?L"Memory":L"Warning",p->text,help?L"\r\n\r\n":L"",help?help:L"");
    if(fix_words(p,fix,140)) { wcscat_s(out,n,L"\r\n\r\nCtrl+.    "); wcscat_s(out,n,fix); }
}
static int problem_at(int pos) {
    for(int i=0;i<problems_here();i++) if(pos>=problems[i].start && pos<=problems[i].end) return i;
    return -1;
}
static void go_problem(int i) {
    if(i<0 || i>=problems_here()) return;
    reveal_code();
    SendMessageW(app->source,EM_SETSEL,problems[i].start,problems[i].start);
    SendMessageW(app->source,EM_SCROLLCARET,0,0); SetFocus(app->source);
    wchar_t text[700]; problem_words(problems+i,text,700);
    for(wchar_t *c=text;*c;c++) if(*c=='\r' || *c=='\n') *c=' ';
    note(text);
}
static void next_problem(void) {
    int n=problems_here(),at=caret(),pick=0;
    if(!n) { note(view?L"No problems found in this file":L"Open the code first"); return; }
    while(pick<n && problems[pick].start<=at) pick++;
    go_problem(pick==n?0:pick);
}
static void fix_problem(void) {
    int at=caret(),n=problems_here(),pick=problem_at(at); wchar_t words[140];
    if(pick<0 || !fix_words(problems+pick,words,140)) {
        /* Otherwise the first repair on the line of the caret. */
        editor_text(); int from=at,to=at; pick=-1;
        while(from && codeText[from-1]!='\r') from--;
        while(codeText[to] && codeText[to]!='\r') to++;
        for(int i=0;i<n && pick<0;i++) if(problems[i].start<=to && problems[i].end>=from && fix_words(problems+i,words,140)) pick=i;
    }
    if(pick<0) { note(L"No quick fix for this line    •    F8  Next problem"); return; }
    Problem p=problems[pick];
    if(missing_include(&p)) { int moved=add_include(); SendMessageW(app->source,EM_SETSEL,at+moved,at+moved); }
    else {
        SendMessageW(app->source,EM_SETSEL,p.fixStart,p.fixEnd);
        SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)p.fix);
    }
    SetTimer(frame,47,30,NULL);
    wchar_t text[200]; swprintf_s(text,200,L"Fixed: %s    •    Ctrl+Z takes it back",words); note(text);
}
/* The Output panel as a list. Double-click a line to go to the place. */
static void list_problems(void) {
    static wchar_t text[PROBLEMS*700]; size_t used=0; int n=problems_here(),row=0;
    wchar_t own[24]; page_file(own,24,settings.kind,active,view==2?2:1);
    PCWSTR file=view<3?own:extraActive>=0?extras[extraActive].name:L"";
    *text=0;
    if(!n) wcscpy(text,L"No problems found.");
    for(int i=0;i<n;i++) {
        const Problem *p=problems+i; PCWSTR help=explain_problem(p); wchar_t fix[140];
        used+=(size_t)swprintf_s(text+used,_countof(text)-used,L"%s(%d,%d)    %s: %s\r\n",file,p->line,p->column,p->error?L"Error":p->safety?L"Memory":L"Warning",p->text); listRow[row++]=i;
        if(help) { used+=(size_t)swprintf_s(text+used,_countof(text)-used,L"        %s\r\n",help); listRow[row++]=i; }
        if(fix_words(p,fix,140)) { used+=(size_t)swprintf_s(text+used,_countof(text)-used,L"        Ctrl+.  %s\r\n",fix); listRow[row++]=i; }
    }
    SetWindowTextW(output,text); listed=row?row:-1;
}
static int open_problem_row(int row) {
    if(row<0 || row>=listed) return 0;
    go_problem(listRow[row]); return 1;
}
/* The status line speaks up when the caret rests on a mistake. */
static void tell_problem(void) {
    int i=problem_at(caret()); if(i<0) return;
    wchar_t text[700]; problem_words(problems+i,text,700);
    for(wchar_t *c=text;*c;c++) if(*c=='\r' || *c=='\n') *c=' ';
    note(text);
}
static int compare_problems(const void *,const void *);
static void take_problems(const Request *r) {
    /* What is known about memory stays until the next look at it. */
    Problem kept[PROBLEMS]; int n=0,errors=0,same=problemPage==active && problemView==view;
    for(int i=0;i<r->problemCount;i++) errors|=r->problems[i].error;
    for(int i=0;i<problemCount && same && !errors && options.safety;i++) if(problems[i].safety) kept[n++]=problems[i];
    problemCount=clamp(r->problemCount,0,PROBLEMS); memcpy(problems,r->problems,(size_t)problemCount*sizeof *problems);
    for(int i=0;i<n && problemCount<PROBLEMS;i++) problems[problemCount++]=kept[i];
    if(n) qsort(problems,(size_t)problemCount,sizeof *problems,compare_problems);
    problemPage=active; problemView=view; problemStamp=r->stamp; safetyStamp=-1;
}
static void count_problems(int *errors,int *warnings) {
    *errors=*warnings=0;
    for(int i=0;i<problems_here();i++) ++*(problems[i].error?errors:warnings);
}
/* Help for whatever is below the pointer. */
static void editor_hover(HWND w,LPARAM lp) {
    static wchar_t text[1200];
    POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)},at={0};
    if(!options.hover || w!=app->source || GetCapture()) return;
    int pos=(int)SendMessageW(w,EM_CHARFROMPOS,0,(LPARAM)&p);
    SendMessageW(w,EM_POSFROMCHAR,(WPARAM)&at,pos);
    if(p.y<at.y || p.y>at.y+dip(options.editorSize+10) || abs(p.x-at.x)>dip(options.editorSize*2)) { hover_tip(w,NULL,-2); return; }
    int i=problem_at(pos);
    if(i>=0) {
        int key=5000000+i;
        if(tipOwner==w && tipKey==key) return;
        hide_tip(); problem_words(problems+i,text,1200); hover_tip(w,text,key); return;
    }
    int n=editor_text(),start=clamp(pos,0,n);
    while(start && wordch(codeText[start-1])) start--;
    if(tipOwner==w && tipKey==start) return;
    int end=start; while(end<n && wordch(codeText[end])) end++;
    wchar_t word[64]; swprintf_s(word,64,L"%.*s",min(63,end-start),codeText+start);
    const struct FunctionHelp *f=*word?function_help(word):NULL;
    if(!f) { hover_tip(w,NULL,-2); return; }
    hide_tip();
    swprintf_s(text,1200,L"%s\r\n\r\n%s%s%s\r\n\r\nExample:\r\n%s",f->syntax,f->help,*f->returns?L"\r\nReturns: ":L"",f->returns,f->example);
    hover_tip(w,text,start);
}
