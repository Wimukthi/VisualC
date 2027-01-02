/* The log in the Output panel: what a build does, when a program starts and
   ends, and what the debugger sees. The text lives here. Lists of problems
   or matches borrow the panel, and the log comes back after them. */
enum { TRACE_NOTE=WM_APP+72, LOG_ROOM=240000, LOG_HEAD=26 };
static wchar_t *logText;
static size_t logUsed;
static int logShown,logAuto; /* logAuto marks a panel that opened because a build failed. */
static ULONGLONG buildStart,runStart;
static void log_end(void) {
    int n=GetWindowTextLengthW(output);
    SendMessageW(output,EM_SETSEL,(WPARAM)n,n); SendMessageW(output,EM_SCROLLCARET,0,0);
}
static void log_show(void) {
    if(logShown) return;
    SetWindowTextW(output,logText?logText:L""); logShown=1; log_end();
    InvalidateRect(frame,NULL,FALSE);
}
static void log_clear(void) {
    logUsed=0; if(logText) *logText=0;
    SetWindowTextW(output,L""); logShown=1; InvalidateRect(frame,NULL,FALSE);
}
static void log_text(PCWSTR s) {
    size_t n=wcslen(s); if(!n || n>=LOG_ROOM/2) return;
    if(!logText && !(logText=calloc(LOG_ROOM,sizeof *logText))) return;
    if(logUsed+n+1>LOG_ROOM) {
        /* Forget the older half at the start of a line. */
        wchar_t *from=wcschr(logText+logUsed/2,'\n'); size_t keep;
        if(!from) { log_clear(); from=logText; } else from++;
        keep=wcslen(from); memmove(logText,from,(keep+1)*sizeof *from); logUsed=keep;
        if(logShown) SetWindowTextW(output,logText),logShown=1;
    }
    memcpy(logText+logUsed,s,(n+1)*sizeof *s); logUsed+=n;
    if(!logShown) return;
    int end=GetWindowTextLengthW(output);
    SendMessageW(output,EM_SETSEL,(WPARAM)end,end); SendMessageW(output,EM_REPLACESEL,FALSE,(LPARAM)s);
}
/* One event with the time it happened. */
static void log_line(PCWSTR format,...) {
    wchar_t text[1200],row[1240]; SYSTEMTIME t; va_list list; GetLocalTime(&t);
    va_start(list,format); _vsnwprintf_s(text,1200,_TRUNCATE,format,list); va_end(list);
    swprintf_s(row,1240,L"%02d:%02d:%02d   %s\r\n",t.wHour,t.wMinute,t.wSecond,text); log_text(row);
}
/* Text of the compiler. Its work folder means nothing to the reader, and
   lone line feeds would run together in the panel. */
static void log_compiler(PCWSTR s) {
    size_t n=wcslen(s); wchar_t *out=malloc((2*n+3)*sizeof *out),*o=out; if(!out) return;
    wchar_t folder[60]; swprintf_s(folder,60,L"build/work%lu/",GetCurrentProcessId()); size_t f=wcslen(folder);
    while(*s) {
        size_t i=0; while(i<f && (s[i]==folder[i] || (s[i]=='\\' && folder[i]=='/'))) i++;
        if(i==f) {
            s+=f; int form=0,used=0;
            if(swscanf(s,L"F%d%*1[/\\]%n",&form,&used)==1 && used) { s+=used; if(!wcsncmp(s,L"state.h",7)) o+=swprintf_s(o,12,L"Form%d ",form); }
            else if(!wcsncmp(s,L"extra",5) && (s[5]=='/' || s[5]=='\\')) s+=6;
            continue;
        }
        if(*s=='\n' && (o==out || o[-1]!='\r')) *o++='\r';
        *o++=*s++;
    }
    if(o>out && o[-1]!='\n') { *o++='\r'; *o++='\n'; }
    *o=0; log_text(out); free(out);
}
/* Threads hand their lines to the window, which owns the log. */
static void post_line(PCWSTR s) { wchar_t *copy=_wcsdup(s); if(copy && !PostMessageW(frame,TRACE_NOTE,0,(LPARAM)copy)) free(copy); }
static void build_step(const char *s) { wchar_t text[300]; swprintf_s(text,300,L"%.290hs",s); post_line(text); }
static void drain_lines(void) {
    MSG m; while(PeekMessageW(&m,frame,TRACE_NOTE,TRACE_NOTE,PM_REMOVE)) { log_line(L"%s",(PCWSTR)m.lParam); free((void *)m.lParam); }
}
static int count_words(PCWSTR s,PCWSTR word) { int n=0; while((s=wcsstr(s,word))!=NULL) { n++; s+=wcslen(word); } return n; }
static void log_exit(HANDLE process,DWORD code,PCWSTR words) {
    FILETIME made,gone,kernel,user; PROCESS_MEMORY_COUNTERS memory={.cb=sizeof memory}; double seconds=0,busy=0;
    if(GetProcessTimes(process,&made,&gone,&kernel,&user)) {
#define TICKS(f) (((ULONGLONG)(f).dwHighDateTime<<32)|(f).dwLowDateTime)
        if(TICKS(gone)>TICKS(made)) seconds=(double)(TICKS(gone)-TICKS(made))/1e7;
        busy=(double)(TICKS(kernel)+TICKS(user))/1e7;
#undef TICKS
    }
    log_line(L"%s%s",words,code?L"":L" with exit code 0");
    if(seconds<=0) return;
    K32GetProcessMemoryInfo(process,&memory,sizeof memory);
    wchar_t peak[60]=L""; if(memory.PeakWorkingSetSize) swprintf_s(peak,60,L" and up to %.1f MB of memory",(double)memory.PeakWorkingSetSize/1048576);
    log_line(L"It ran for %.1f s and used %.2f s of processor time%s",seconds,busy,peak);
}
