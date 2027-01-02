/* Start runs programs with every use of memory watched. At the first mistake
   the program ends and leaves a report. It is turned into plain words here,
   and the editor goes to the line. Exported programs are never watched. */
#define CHECKED 2
static const struct { PCWSTR kind,words,help; } faultWords[]={
    {L"use-after-free",L"Used memory that was already given back",L"After free the memory can belong to something else. Use it before free, and set the pointer to NULL right after free."},
    {L"double-free",L"Gave the same memory back twice",L"free works once for each malloc. Set the pointer to NULL after free, because free(NULL) does nothing."},
    {L"not malloc()-ed",L"Gave back memory that did not come from malloc",L"Only pass pointers to free that malloc, calloc, realloc or _wcsdup returned."},
    {L"buffer-underflow",L"Went in front of the beginning of an array",L"The first element has the number 0. Nothing in front of it belongs to the array."},
    {L"buffer-overflow",L"Went past the end of an array",L"An array of 5 has the numbers 0 to 4. Every text also needs one place for its end."},
    {L"use-after-scope",L"Used a variable that no longer exists",L"A variable disappears at the closing brace of its block. Declare it outside of the block."},
    {L"stack-overflow",L"Ran out of room for function calls",L"A function probably calls itself without an end, or a local array is very large. Use malloc for large arrays."},
    {L"divide-by-zero",L"Divided by zero",L"Ask whether the number is 0 before you divide by it."},
    {L"param-overlap",L"Copied text or memory onto itself",L"Use memmove when the two places overlap."},
    {L"access-violation",L"Used an address that does not exist",L"The pointer was never set, or it is NULL because something failed. Ask first, for example: if (!p) return;"},
};
static int checker_ready(wchar_t *bin,size_t n) {
    wchar_t file[MAX_PATH+100],clang[MAX_PATH]; if(!clang_path(clang)) return 0;
    *wcsrchr(clang,'\\')=0; *wcsrchr(clang,'\\')=0; swprintf_s(bin,n,L"%s\\x86_64-w64-mingw32\\bin",clang);
    swprintf_s(file,MAX_PATH+100,L"%s\\libc++.dll",bin); if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) return 0;
    swprintf_s(file,MAX_PATH+100,L"%s\\libclang_rt.asan_dynamic-x86_64.dll",bin); return GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES;
}
static int can_watch(void) { wchar_t bin[MAX_PATH+40]; return options.watch && runnable(settings.kind) && checker_ready(bin,MAX_PATH+40); }
static int watch_report(wchar_t *file,int erase) {
    wchar_t pattern[200]; WIN32_FIND_DATAW item; int found=0; swprintf_s(pattern,200,L"%s\\mistake.*",jobdir);
    HANDLE find=FindFirstFileW(pattern,&item); if(find==INVALID_HANDLE_VALUE) return 0;
    do { wchar_t name[MAX_PATH+200]; swprintf_s(name,MAX_PATH+200,L"%s\\%s",jobdir,item.cFileName); if(erase) DeleteFileW(name); else if(!found) wcscpy_s(file,300,name); found=1; } while(FindNextFileW(find,&item));
    FindClose(find); return found;
}
/* Only the program that is being started gets these settings. */
static void watch_program(int on) {
    static wchar_t *before; wchar_t bin[MAX_PATH+40],folder[MAX_PATH],text[MAX_PATH+120];
    if(!on) { if(before) { SetEnvironmentVariableW(L"PATH",before); SetEnvironmentVariableW(L"ASAN_OPTIONS",NULL); free(before); before=NULL; } return; }
    watch_report(NULL,1); if(cacheMode!=CHECKED || !checker_ready(bin,MAX_PATH+40)) return;
    DWORD n=GetEnvironmentVariableW(L"PATH",NULL,0); size_t room=n+wcslen(bin)+3; wchar_t *path=malloc(room*sizeof *path); before=malloc((n+1)*sizeof *before);
    if(path && before) {
        *before=0; GetEnvironmentVariableW(L"PATH",before,n+1); swprintf_s(path,room,L"%s;%s",bin,before); SetEnvironmentVariableW(L"PATH",path);
        GetFullPathNameW(jobdir,MAX_PATH,folder,NULL); swprintf_s(text,MAX_PATH+120,L"log_path='%s\\mistake':allocator_may_return_null=1",folder); SetEnvironmentVariableW(L"ASAN_OPTIONS",text);
    } else { free(before); before=NULL; }
    free(path);
}
/* Finds the first line of the report at or after a place that belongs to
   the project: 0 when there is none, otherwise the line in the file. */
static int own_line(PCWSTR from,PCWSTR to,wchar_t *name,int *page) {
    wchar_t folder[MAX_PATH]; GetFullPathNameW(jobdir,MAX_PATH-2,folder,NULL); wcscat(folder,L"\\"); size_t n=wcslen(folder);
    for(PCWSTR p=from;(p=wcsstr(p,L" in "))!=NULL && (!to || p<to);p+=4) {
        PCWSTR end=p+wcscspn(p,L"\r\n"),at=p; wchar_t part[200];
        while(at<end && _wcsnicmp(at,folder,n)) at++;
        if(at>=end || (size_t)(end-at)-n>=200) continue;
        swprintf_s(part,200,L"%.*s",(int)((size_t)(end-at)-n),at+n); wchar_t *colon=wcschr(part,':'); if(!colon) continue;
        *colon=0; int line=_wtoi(colon+1),form=0; for(wchar_t *c=part;*c;c++) if(*c=='/') *c='\\';
        PCWSTR base=wcsrchr(part,'\\'); base=base?base+1:part; if(line<1) continue;
        if(!_wcsnicmp(part,L"extra\\",6)) *page=-1;
        else if(part[0]=='F' && iswdigit(part[1])) { form=_wtoi(part+1); *page=form-1; } else continue;
        wcscpy_s(name,80,base); if(form<0 || form>forms) continue;
        return line;
    }
    return 0;
}
static int show_mistake(void) {
    wchar_t file[300],name[80]=L"",other[80]=L"",text[2000],extra[300]=L""; static wchar_t log[CAP]; int page=0,page2=0;
    if(cacheMode!=CHECKED || !watch_report(file,0) || !read_file(file,log)) return 0;
    PCWSTR head=wcsstr(log,L"ERROR: AddressSanitizer: "); if(!head || !wcsstr(head,L"ABORTING")) return 0;
    wchar_t kind[200]; swprintf_s(kind,200,L"%.*s",(int)min(199,wcscspn(head+25,L"\r\n")),head+25);
    PCWSTR words=L"Used memory in a wrong way",help=L"The report names the place."; int before_=wcsstr(head,L"bytes before ")!=NULL;
    for(size_t i=0;i<_countof(faultWords);i++) if(wcsstr(kind,before_ && faultWords[i].kind[0]=='b' && wcsstr(kind,L"buffer-overflow")?L"buffer-overflow":faultWords[i].kind)) {
        if(before_ && wcsstr(kind,L"buffer-overflow") && wcscmp(faultWords[i].kind,L"buffer-underflow")) continue;
        words=faultWords[i].words; help=faultWords[i].help; break;
    }
    PCWSTR first=wcsstr(head,L"\n\n"),crlf=wcsstr(head,L"\r\n\r\n"); if(crlf && (!first || crlf<first)) first=crlf;
    int line=own_line(head,first,name,&page);
    PCWSTR freed=wcsstr(head,L"freed by thread"),made=wcsstr(head,L"allocated by thread"),over=wcsstr(head,L"<== Memory access");
    if(over) {
        PCWSTR row=over; while(row>log && row[-1]!='\n') row--;
        PCWSTR open=wcschr(row,'\''),close=open?wcschr(open+1,'\''):NULL; if(close && close<over) swprintf_s(extra,300,L"The array is %.*s.\r\n",(int)min(60,close-open-1),open+1);
    }
    if(freed) { int n=own_line(freed,made && made>freed?made:NULL,other,&page2); if(n) swprintf_s(extra,300,L"free was called in line %d of %s.\r\n",n,other); }
    else if(made) { int n=own_line(made,NULL,other,&page2); PCWSTR size=wcsstr(head,L"-byte region"),s=size; while(s && s>head && iswdigit(s[-1])) s--;
        if(n) swprintf_s(extra,300,L"The memory comes from line %d of %s%s%.*s%s.\r\n",n,other,size?L" and has room for ":L"",size?(int)(size-s):0,size?s:L"",size?L" bytes":L""); }
    if(line) swprintf_s(text,2000,L"%s\r\n%s, line %d\r\n\r\n%s%s\r\n\r\nYour program was stopped there, so the mistake cannot damage anything else.",words,name,line,extra,help);
    else swprintf_s(text,2000,L"%s\r\n\r\n%s%s\r\n\r\nYour program was stopped.",words,extra,help);
    watch_report(NULL,1);
    if(line && page>=0) { goto_page(page,_wcsicmp(name,L"state.h") && _wcsicmp(name,L"Main.h")?1:2); }
    else if(line) for(int i=0;i<extraCount;i++) if(!_wcsicmp(extras[i].name,name)) { open_extra(i); break; }
    if(line) { int at=row_start(line); if(at>=0) { editor_text(); SendMessageW(app->source,EM_SETSEL,at+(int)wcsspn(codeText+at,L" \t"),line_end(codeText,at)); SendMessageW(app->source,EM_SCROLLCARET,0,0); } }
    log_line(L"The program was stopped because of a mistake with memory"); log_text(text); log_text(L"\r\n"); log_show(); showlog=1; logAuto=0; arrange(); highlight();
    wchar_t message[300]; if(line) swprintf_s(message,300,L"%s in line %d    •    Output explains it",words,line); else swprintf_s(message,300,L"%s    •    Output explains it",words);
    note(message); SetForegroundWindow(frame); return 1;
}
