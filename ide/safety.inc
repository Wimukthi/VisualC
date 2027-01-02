/* A second look at the code for mistakes with memory. When a file has no
   errors, the analyzer of the bundled compiler follows every way through it in
   the background. Its findings join the ones of the compiler in the editor. */
#define SAFETY_READY (WM_APP+34)
static const struct { PCWSTR find,step; int mark; PCWSTR words,help; } safetyWords[]={
#define SAFETY(find,step,mark,words,help) {VC_WIDEN(find),VC_WIDEN(step),mark,VC_WIDEN(words),VC_WIDEN(help)},
#include "safety.def"
};
static PCWSTR safety_find(int number) { return number>0 && number<=(int)_countof(safetyWords)?safetyWords[number-1].find:L""; }
typedef struct {
    char *text; wchar_t *wide; int stamp,page,view,count,ok;
    wchar_t dir[160],clang[MAX_PATH];
    Problem found[PROBLEMS];
} Safety;
static HANDLE safetyThread;
static int clang_path(wchar_t *out) {
    wchar_t root[MAX_PATH]=L"build\\compiler"; FILE *f=_wfopen(L"build\\compiler.path",L"rb");
    if(f) { char s[MAX_PATH]={0}; if(fgets(s,MAX_PATH-20,f)) { s[strcspn(s,"\r\n")]=0; MultiByteToWideChar(CP_ACP,0,s,-1,root,MAX_PATH-20); } fclose(f); }
    wcscat(root,L"\\bin\\clang.exe"); return GetFullPathNameW(root,MAX_PATH,out,NULL) && GetFileAttributesW(out)!=INVALID_FILE_ATTRIBUTES;
}
static char *run_clang(PCWSTR clang,PCWSTR arguments) {
    SECURITY_ATTRIBUTES inherit={sizeof inherit,NULL,TRUE}; HANDLE from,to,nothing; DWORD n; size_t used=0,room=65536;
    wchar_t line[3000]; char *out=malloc(room);
    if(!out || !CreatePipe(&from,&to,&inherit,0)) { free(out); return NULL; }
    SetHandleInformation(from,HANDLE_FLAG_INHERIT,0); nothing=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,3,&inherit,OPEN_EXISTING,0,NULL);
    swprintf_s(line,3000,L"\"%s\" %s",clang,arguments);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi; si.dwFlags=STARTF_USESTDHANDLES; si.hStdOutput=si.hStdError=to; si.hStdInput=nothing;
    int ok=CreateProcessW(clang,line,NULL,NULL,TRUE,CREATE_NO_WINDOW|BELOW_NORMAL_PRIORITY_CLASS,NULL,NULL,&si,&pi); CloseHandle(to); CloseHandle(nothing);
    if(ok) {
        while(ReadFile(from,out+used,(DWORD)(room-1-used),&n,NULL) && n) {
            used+=n;
            if(room-used<4096 && room<4000000) { char *more=realloc(out,room*2); if(!more) break; out=more; room*=2; }
            if(room-used<2) break;
        }
        CloseHandle(from); WaitForSingleObject(pi.hProcess,20000); CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    } else CloseHandle(from);
    out[used]=0; if(!ok) { free(out); return NULL; }
    return out;
}
/* Offset in the editor of a line and a byte column. */
static int safety_place(const Safety *s,int row,int column) {
    const char *at=s->text; int base=0,size;
    while(--row>0) { const char *next=strchr(at,'\n'); if(!next) return -1; at=next+1; }
    for(const char *p=s->text;p<at;) { int part=(int)min(at-p,1000000); base+=MultiByteToWideChar(CP_UTF8,0,p,part,NULL,0); p+=part; }
    size=(int)min(strcspn(at,"\n"),(size_t)max(0,column-1)); return base+(size?MultiByteToWideChar(CP_UTF8,0,at,size,NULL,0):0);
}
static int line_begin(PCWSTR s,int at) { while(at && s[at-1]!='\r' && s[at-1]!='\n') at--; return at; }
static int line_end(PCWSTR s,int at) { while(s[at] && s[at]!='\r' && s[at]!='\n') at++; return at; }
static int indent_at(PCWSTR s,int line,wchar_t *out) { int n=0; while(n<40 && (s[line+n]==' ' || s[line+n]=='\t')) { out[n]=s[line+n]; n++; } out[n]=0; return n; }
/* The first line of the function around a place, or -1. */
static int function_line(PCWSTR s,int at) {
    for(int line=line_begin(s,at);;line=line_begin(s,line-1)) {
        int end=line_end(s,line); PCWSTR open=wcschr(s+line,'(');
        if((iswalpha(s[line]) || s[line]=='_') && open && open<s+end && s[end-1]!=';') return line;
        if(!line) return -1;
    }
}
static int named_call(PCWSTR s,int from,int to,PCWSTR function,PCWSTR name) {
    size_t n=wcslen(function);
    for(PCWSTR p=s+from;(p=wcsstr(p,function))!=NULL && p<s+to;p+=n) {
        PCWSTR q=p+n; while(*q==' ' || *q=='(') q++;
        if((p==s || !wordch(p[-1])) && !wcsncmp(q,name,wcslen(name)) && !wordch(q[wcslen(name)])) return 1;
    }
    return 0;
}
/* Repairs that are right in every case. Anything doubtful stays with the person. */
static void safety_fix(const Safety *s,Problem *p,PCWSTR message,PCWSTR name,int end) {
    PCWSTR t=s->wide; wchar_t pad[44]; int top=function_line(t,end),bottom=end;
    #define REPAIR(a,b,...) do { p->fixStart=a; p->fixEnd=b; p->fixable=1; swprintf_s(p->fix,120,__VA_ARGS__); } while(0)
    if(wcsstr(message,L"[text of any length]") || wcsstr(message,L"[text too long]")) {
        PCWSTR call=t+p->start; int wide=!wcsncmp(call,L"wcscpy",6); if(!wide) return;
        if(wcsstr(t,L"\"vc.h\"")) REPAIR(p->start,p->start+6,L"CopyText");
        return;
    }
    if(wcsstr(message,L"[size too large]")) {
        PCWSTR open=wcschr(t+p->start,'('),comma=open?wcschr(open,','):NULL,next=comma?wcschr(comma+1,','):NULL; if(!next || next>t+line_end(t,p->start) || comma-open>40) return;
        for(PCWSTR q=open+1;q<comma;q++) if(!wordch(*q) && !wcschr(L" .->",*q)) return;
        int n=(int)(comma-open-1); PCWSTR from=open+1; while(n && *from==' ') { from++; n--; }
        REPAIR((int)(comma+1-t),(int)(next-t),L" sizeof %.*s / sizeof *%.*s",n,from,n,from); return;
    }
    if(!*name || top<0) return;
    while(t[bottom] && !((t[bottom]=='\r' || t[bottom]=='\n') && t[bottom+1]=='}')) bottom++;
    if(wcsstr(message,L"leak of memory")) {
        /* Only when nothing frees it yet and the function ends right here. */
        if(named_call(t,top,bottom,L"free",name) || t[end]!='}' || line_begin(t,end)!=end) return;
        REPAIR(end,end,L"    free(%.50s);\r",name); return;
    }
    if(wcsstr(message,L"after the end of")) {
        for(int line=line_begin(t,p->start),n=0;n<4 && line>=top;n++) {
            int stop=line_end(t,line); PCWSTR loop=wcsstr(t+line,L"for"),sign=loop && loop<t+stop?wcsstr(loop,L"<="):NULL;
            if(sign && sign<t+stop) { PCWSTR other=wcsstr(sign+2,L"<="); if(!other || other>=t+stop) REPAIR((int)(sign-t),(int)(sign-t)+2,L"<"); return; }
            if(!line) return;
            line=line_begin(t,line-1);
        }
        return;
    }
    if(wcsstr(message,L"ull pointer")) {
        wchar_t head[120]; swprintf_s(head,120,L"%.*s",min(119,(int)(wcschr(t+top,'(')-(t+top))),t+top);
        PCWSTR back=wcschr(head,'*')?L"return NULL;":wcsstr(head,L"void")?L"return;":wcsstr(head,L"int")?L"return 0;":NULL;
        for(int line=line_begin(t,p->start);back && line>top;) {
            line=line_begin(t,line-1); int stop=line_end(t,line); wchar_t row[300]; swprintf_s(row,300,L"%.*s",min(299,stop-line),t+line);
            wchar_t *at=wcsstr(row,name),*call=wcsstr(row,L"alloc("); if(!call) call=wcsstr(row,L"open("); if(!call) call=wcsstr(row,L"wcsdup(");
            if(!at || !call || at>call || (at>row && wordch(at[-1])) || wordch(at[wcslen(name)])) continue;
            if(stop-line>298 || row[wcslen(row)-1]!=';') return;
            indent_at(t,line,pad); REPAIR(stop,stop,L"\r%sif (!%.40s) %s",pad,name,back); return;
        }
    }
    #undef REPAIR
}
static void safety_word(const Safety *s,Problem *p) {
    PCWSTR t=s->wide; int a=p->start;
    while(a && (!t[a] || t[a]=='\r' || t[a]=='\n' || t[a]==' ')) a--;
    int b=a;
    if(wordch(t[a])) { while(a && wordch(t[a-1])) a--; while(wordch(t[b])) b++; } else b=a+1;
    p->start=a; if(p->end<b || p->end<=a) p->end=b;
}
static void finish_finding(Safety *s,Problem *p,PCWSTR message,int stepRow,int stepColumn) {
    wchar_t name[64]=L""; int k=0,n=(int)_countof(safetyWords);
    while(k<n && !wcsstr(message,safetyWords[k].find)) k++;
    /* The variable stands in the last pair of quotation marks. */
    PCWSTR close=wcsrchr(message,'\''),open=close; if(close) while(open>message && *--open!='\'') {}
    if(close && open<close) swprintf_s(name,64,L"%.*s",(int)min(63,close-open-1),open+1);
    for(PCWSTR c=name;*c;c++) if(!wordch(*c) && *c!='.' && *c!='-' && *c!='>') { *name=0; break; }
    int end=p->start;
    if(k<n) {
        PCWSTR words=safetyWords[k].words; wchar_t *out=p->text; size_t room=300; *out=0; p->safety=k+1;
        if(safetyWords[k].mark && stepRow) { int at=safety_place(s,stepRow,stepColumn); if(at>=0) { p->start=at; p->end=at; p->line=stepRow; p->column=stepColumn; } }
        for(;*words && room>70;) {
            int w;
            if(!wcsncmp(words,L"{name}",6)) { w=swprintf_s(out,room,L"%s",*name?name:words==safetyWords[k].words?L"This":L"the array"); words+=6; }
            else if(!wcsncmp(words,L" in line {line}",15)) { w=stepRow?swprintf_s(out,room,L" in line %d",stepRow):0; words+=15; }
            else { *out=*words++; out[1]=0; w=1; }
            out+=w; room-=(size_t)w;
        }
    } else { lstrcpynW(p->text,message,300); wchar_t *flag=wcsrchr(p->text,'['); if(flag && flag>p->text) flag[-1]=0; p->safety=n+1; }
    safety_word(s,p); safety_fix(s,p,message,name,end);
    for(int i=0;i<s->count-1;i++) if(s->found[i].line==p->line && (s->found[i].start==p->start || !wcscmp(s->found[i].text,p->text))) { s->count--; return; }
}
/* file:line:column:{ranges}: warning: message [name] */
static void read_findings(Safety *s,char *out) {
    Problem *p=NULL; wchar_t message[600]=L""; int stepRow=0,stepColumn=0; PCWSTR step=L"";
    for(char *ctx,*row=strtok_s(out,"\r\n",&ctx);;row=strtok_s(NULL,"\r\n",&ctx)) {
        char *at=row?strstr(row,"Check.c:"):NULL; int line=0,column=0,warning;
        if(row && !at) continue;
        if(row && sscanf(at+8,"%d:%d",&line,&column)!=2) continue;
        char *words=row?strstr(at,": warning: "):NULL; warning=words!=NULL;
        if(row && !warning && !(words=strstr(at,": note: "))) continue;
        if(!row || warning) {
            if(p) finish_finding(s,p,message,stepRow,stepColumn);
            if(!row || s->count>=PROBLEMS) return;
            p=s->found+s->count++; memset(p,0,sizeof *p); stepRow=0;
            MultiByteToWideChar(CP_UTF8,0,words+11,-1,message,600); message[599]=0;
            p->line=line; p->column=column; p->start=p->end=max(0,safety_place(s,line,column));
            int a,b,c,d; char *range=strchr(at,'{');
            if(range && range<words && sscanf(range,"{%d:%d-%d:%d}",&a,&b,&c,&d)==4 && a==line && c==line && b<=column && d>column) { p->start=max(0,safety_place(s,a,b)); p->end=max(p->start,safety_place(s,c,d)); }
            step=L""; for(size_t i=0;i<_countof(safetyWords);i++) if(wcsstr(message,safetyWords[i].find)) { step=safetyWords[i].step; break; }
        } else if(*step) {
            wchar_t note_[200]; if(!MultiByteToWideChar(CP_UTF8,0,words+8,-1,note_,200)) continue;
            if(wcsstr(note_,step)) { stepRow=line; stepColumn=column; }
        }
    }
}
static DWORD WINAPI safety_worker(void *arg) {
    Safety *s=arg; wchar_t name[200],flags[1400],line[2400]; swprintf_s(name,200,L"%s\\Check.c",s->dir);
    s->text=utf8(s->wide); FILE *f=s->text?_wfopen(name,L"wb"):NULL; size_t n=s->text?strlen(s->text):0; int ok=f && fwrite(s->text,1,n,f)==n; if(f && fclose(f)) ok=0;
    swprintf_s(flags,1400,L"-std=c17 -fno-trigraphs -fms-extensions -D_WIN32_WINNT=0x0A00 -DNTDDI_VERSION=0x0A000008 -D__USE_MINGW_ANSI_STDIO=0 -D_CRT_STDIO_LEGACY_WIDE_SPECIFIERS "
        L"-Wno-everything -include native/safety.h -I. \"-I%s\" -fno-caret-diagnostics -fno-color-diagnostics -fdiagnostics-print-source-range-info \"%s\"",s->dir,name);
    char *out=NULL;
    if(ok) {
        swprintf_s(line,2400,L"-fsyntax-only %s -Wuser-defined-warnings -Wconditional-uninitialized",flags);
        out=run_clang(s->clang,line); if(out) { read_findings(s,out); free(out); s->ok=1; }
        swprintf_s(line,2400,L"--analyze -Xclang -analyzer-output=text -Xclang -analyzer-checker=core,unix.Malloc,unix.MallocSizeof,unix.MismatchedDeallocator,unix.Stream,unix.cstring,security.ArrayBound,security.PointerSub,security.VAList,alpha.unix.cstring.OutOfBounds "
            L"-Xclang -analyzer-disable-checker=deadcode -Xclang -analyzer-max-loop -Xclang 40 -Xclang -analyzer-config -Xclang unroll-loops=true,suppress-inlined-defensive-checks=false,suppress-null-return-paths=false %s",flags);
        out=run_clang(s->clang,line); if(out) { read_findings(s,out); free(out); }
    }
    PostMessageW(frame,SAFETY_READY,0,(LPARAM)s); return 0;
}
static void start_safety(int stamp) {
    if(!options.safety || editor_text()>HEAVY || safetyThread || view==2 || stamp!=textVersion) return;
    for(int i=0;i<problemCount;i++) if(problems[i].error) return;
    Safety *s=calloc(1,sizeof *s); if(!s) return;
    swprintf_s(s->dir,160,L"%s\\semantic",jobdir); s->stamp=stamp; s->page=active; s->view=view;
    s->wide=text_copy(shown_code());
    if(s->wide && clang_path(s->clang)) safetyThread=CreateThread(NULL,0,safety_worker,s,0,NULL);
    if(!safetyThread) { free(s->text); free(s->wide); free(s); }
}
static int compare_problems(const void *a,const void *b) { const Problem *p=a,*q=b; return p->start!=q->start?p->start-q->start:q->error-p->error; }
static void show_problems(void) {
    highlight(); damage_gutter(); damage_badge(); if(showlog && listed && listed!=-2) list_problems();
}
static void safety_result(Safety *s) {
    CloseHandle(safetyThread); safetyThread=NULL;
    if(s->ok && s->stamp==textVersion && s->page==active && s->view==view && problemPage==active && problemView==view) {
        int n=0,before=problemCount; for(int i=0;i<problemCount;i++) if(!problems[i].safety) problems[n++]=problems[i];
        int own=n;
        for(int i=0;i<s->count && n<PROBLEMS;i++) {
            const Problem *p=s->found+i; int known=0;
            for(int j=0;j<own;j++) known|=problems[j].line==p->line && problems[j].start<=p->end && problems[j].end>=p->start;
            /* One variable without a value is one mistake, however often it is used. */
            if(wcsstr(safety_find(p->safety),L"garbage") || wcsstr(safety_find(p->safety),L"uninitialized"))
                for(int j=0;j<n;j++) known|=wcsstr(problems[j].text,L"uninitialized") || wcsstr(problems[j].text,L"no value here") || wcsstr(problems[j].text,L"never set");
            if(!known) problems[n++]=*p;
        }
        problemCount=n; qsort(problems,(size_t)n,sizeof *problems,compare_problems);
        if(n || before) { show_problems(); tell_problem(); }
        safetyStamp=s->stamp;
    } else if(s->stamp!=textVersion && problemPage==active) start_safety(problemStamp);
    free(s->text); free(s->wide); free(s);
}
static PCWSTR safety_help(int number) { return number>0 && number<=(int)_countof(safetyWords)?safetyWords[number-1].help:NULL; }
