#include "../native/service.h"
#define SEMANTIC_READY (WM_APP+33)
typedef struct { Request result; wchar_t *layout,*wide,*wideState; } Analysis; /* The worker turns wide into UTF-8. */
static HMODULE llvm,service;
static HANDLE analysisThread;
static ULONGLONG analysisBegan;
static int checkWait=600; /* How long typing has to rest before the next check. */
static Analysis *pending;
static int revision,semanticRows,referencePage=-1,listed;
static void reference_reset(void) { referencePage=-1; }
static WNDPROC oldOutput;
static int reference_place(wchar_t *buf) {
    int ln,col,tab=0;
    if(swscanf(buf,L"Form.c(%d,%d)",&ln,&col)==2) tab=1;
    if(swscanf(buf,L"state.h(%d,%d)",&ln,&col)==2) tab=2;
    if(!tab || ln<1 || col<1) return 0;
    switch_view(tab);
    int n=editor_text(),at=row_start(ln);
    if(at<0 || at>=n) return 0;
    while(col>1 && at<n && letter(at)!='\r') {
        int size=IS_HIGH_SURROGATE(letter(at)) && at+1<n?2:1;
        col-=WideCharToMultiByte(CP_UTF8,0,(wchar_t[]){letter(at),letter(at+1)},size,NULL,0,NULL,NULL);
        at+=size;
    }
    int end=at; while(end<n && wordch(letter(end))) end++;
    SendMessageW(app->source,EM_SETSEL,at,end);
    SendMessageW(app->source,EM_SCROLLCARET,0,0); return 1;
}
static int open_problem_row(int row),open_hit_row(int row);
static void output_menu(int x,int y);
static int open_log_row(HWND w,int row);
static LRESULT CALLBACK output_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_CONTEXTMENU) {
        POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}; if(p.x==-1 && p.y==-1) { p=(POINT){dip(8),dip(8)}; ClientToScreen(w,&p); }
        output_menu(p.x,p.y); return 0;
    }
    if(msg==WM_SETTEXT) { referencePage=-1; listed=logShown=0; InvalidateRect(frame,NULL,FALSE); }
    if(msg==WM_LBUTTONDBLCLK) {
        int row=HIWORD(SendMessageW(w,EM_CHARFROMPOS,0,lp));
        if(logShown && open_log_row(w,row)) return 0;
        if((listed>0 && open_problem_row(row)) || open_hit_row(row)) return 0;
        if(referencePage==active) {
            wchar_t buf[220]={219};
            int len=(int)SendMessageW(w,EM_GETLINE,row,(LPARAM)buf);
            buf[clamp(len,0,219)]=0;
            if(reference_place(buf)) return 0;
        }
    }
    return CallWindowProcW(oldOutput,w,msg,wp,lp);
}
static wchar_t signatures[128][256];
static int (*analyzeCode)(Request *);
static void (*releaseCode)(void);
static void free_analysis(Analysis *a) {
    if (a) { free(a->layout); free(a->wide); free(a->wideState); free(a->result.state); free(a->result.text); free(a); }
}
static char *utf8(PCWSTR s) {
    int n=WideCharToMultiByte(CP_UTF8,0,s,-1,NULL,0,NULL,NULL);
    char *data=malloc(n);
    if (data) {
        WideCharToMultiByte(CP_UTF8,0,s,-1,data,n,NULL,NULL);
        for (int i=0;i<n;i++) if(data[i]=='\r' && data[i+1]!='\n') data[i]='\n';
    }
    return data;
}
static int load_service(void) {
    if (analyzeCode && releaseCode) return 1;
    wchar_t abs[MAX_PATH];
    if(!GetModuleFileNameW(NULL,abs,MAX_PATH)) return 0;
    for(int i=0;i<3;i++) { wchar_t *slash=wcsrchr(abs,L'\\'); if(!slash) return 0; *slash=0; }
    if(wcslen(abs)>MAX_PATH-25) return 0;
    wcscat(abs,L"\\native\\libclang.dll");
    if(GetFileAttributesW(abs)==INVALID_FILE_ATTRIBUTES) {
        FILE *root=_wfopen(L"build\\install.path",L"rb");
        if(root) {
            wchar_t saved[MAX_PATH]={0};
            size_t n=fread(saved,sizeof(wchar_t),MAX_PATH-24,root); fclose(root);
            if(n && saved[n-1]==0) swprintf_s(abs,MAX_PATH,L"%s\\native\\libclang.dll",saved);
        }
    }
    if (!llvm) llvm=LoadLibraryExW(abs,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!llvm) return 0;
    GetModuleFileNameW(NULL,abs,MAX_PATH);
    wcscpy(wcsrchr(abs,'\\')+1,L"semantic.dll");
    if (!service) service=LoadLibraryExW(abs,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!service) return 0;
    FARPROC a=GetProcAddress(service,"analyze"),b=GetProcAddress(service,"release_service");
    memcpy(&analyzeCode,&a,sizeof a); memcpy(&releaseCode,&b,sizeof b);
    return analyzeCode && releaseCode;
}
static void unload_service(void) {
    if (analysisThread) return;
    if (releaseCode) releaseCode();
    if (service) FreeLibrary(service);
    if (llvm) FreeLibrary(llvm);
    service=llvm=NULL; analyzeCode=NULL; releaseCode=NULL;
}
static int run_analysis(Analysis *a) {
    static int checked;
    if(!checked) {
        checked=1;
        if(GetFileAttributesW(L"build\\includes.txt")==INVALID_FILE_ATTRIBUTES)
            build_includes();
    }
    static wchar_t *last;
    static char *priorState;
    Request *r=&a->result;
    if(!r->text) { r->text=utf8(a->wide); r->state=utf8(a->wideState); free(a->wide); free(a->wideState); a->wide=a->wideState=NULL; if(!r->text || !r->state) return 0; }
    wchar_t name[200],dir[160];
    sprintf(r->dir,"build/work%lu/semantic",GetCurrentProcessId());
    swprintf_s(dir,160,L"%hs",r->dir);
    CreateDirectoryW(jobdir,NULL); CreateDirectoryW(dir,NULL);
    swprintf_s(name,200,L"%s\\state.h",dir);
    /* Adding or removing a project file clears this folder. */
    if (!priorState || strcmp(priorState,r->state) || GetFileAttributesW(name)==INVALID_FILE_ATTRIBUTES) {
        FILE *headerFile=_wfopen(name,L"wb");
        if (!headerFile) return 0;
        fputs(r->state,headerFile); if (fclose(headerFile)) return 0;
        free(priorState); priorState=_strdup(r->state);
    }
    swprintf_s(name,200,L"%s\\Main.ui.h",dir);
    if (!last || wcscmp(last,a->layout) || GetFileAttributesW(name)==INVALID_FILE_ATTRIBUTES) {
        swprintf_s(name,200,L"%s\\Main.form",dir);
        if (!write_file(name,a->layout) || semantic_header(r->dir)) return 0;
        free(last); last=_wcsdup(a->layout);
    }
    return load_service() && analyzeCode(r);
}
static DWORD WINAPI analyze_worker(void *arg) {
    Analysis *a=arg;
    int ok=run_analysis(a);
    PostMessageW(frame,SEMANTIC_READY,ok,(LPARAM)a);
    return 0;
}
/* At most one libclang job and one pending snapshot. A burst of typing
   replaces the pending copy. The UI thread rejects stale results by revision. */
static void schedule_analysis(Analysis *a) {
    if (analysisThread) {
        free_analysis(pending); pending=a; return;
    }
    analysisBegan=GetTickCount64(); analysisThread=CreateThread(NULL,0,analyze_worker,a,0,NULL);
    if (!analysisThread) free_analysis(a);
}
static Analysis *analysis_input(int mode,int pos,int start) {
    PCWSTR extra=view==3 && extraActive>=0?extras[extraActive].name:NULL;
    if(hostFile>=0 || (view==3 && (!extra || _wcsicmp(wcsrchr(extra,L'.'),L".c")))) return NULL;
    /* Forms can include the project's headers. Keep copies for the service. */
    static int writtenExtras;
    if(writtenExtras!=extraRevision) {
        wchar_t dir[160]; swprintf_s(dir,160,L"%s\\semantic",jobdir);
        CreateDirectoryW(jobdir,NULL);
        if(snapshot_extras(dir)) writtenExtras=extraRevision;
    }
    if(plain()) {
        /* The service keeps the header of the main source as state.h. */
        wchar_t dir[160],file[200]; swprintf_s(dir,160,L"%s\\semantic",jobdir); swprintf_s(file,200,L"%s\\Main.h",dir);
        CreateDirectoryW(jobdir,NULL); CreateDirectoryW(dir,NULL);
        if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) write_file(file,L"#pragma once\n#include \"state.h\"\n");
    }
    Analysis *a=calloc(1,sizeof *a);
    if (!a) return NULL;
    Request *r=&a->result;
    if(extra) sprintf_s(r->file,sizeof r->file,"%ls",extra);
    r->stamp=textVersion; r->mode=mode; r->page=active; r->tab=view; r->serial=revision; r->pos=pos; r->start=start;
    const Code *c=shown_code(); a->wide=view!=2?text_copy(c):_wcsdup(source[0]); a->wideState=view==2?text_copy(c):_wcsdup(source[1]);
    PCWSTR serialized=serialize_page(&doc);
    a->layout=serialized?_wcsdup(serialized):NULL;
    if (!a->wide || !a->wideState || !a->layout) { free_analysis(a); return NULL; }
    int at=mode==VC_COMPLETE?start:pos;
    int l=row_of(c,at),begin=begin_of(c,l); wchar_t *piece=malloc(((size_t)max(at-begin,pos-start)+1)*sizeof *piece);
    if(!piece) { free_analysis(a); return NULL; }
    r->row=l+1; r->column=1+WideCharToMultiByte(CP_UTF8,0,piece,copy_text(c,begin,at,piece),NULL,0,NULL,NULL);
    if (mode==VC_COMPLETE && pos>start) WideCharToMultiByte(CP_UTF8,0,piece,copy_text(c,start,pos,piece),r->prefix,255,NULL,NULL);
    free(piece);
    return a;
}
static void semantic_query(int mode) {
    if(hostFile>=0) { if(mode!=VC_IDLE) note(L"Use F5 for full IDE project diagnostics"); return; }
    if(view==3 && extraActive>=0 && !_wcsicmp(wcsrchr(extras[extraActive].name,L'.'),L".h")) { if(mode!=VC_IDLE) note(L"Headers are checked together with the .c files that include them."); return; }
    if (!view) switch_view(1);
    KillTimer(frame,45);
    if(mode!=VC_IDLE) { revision++; ShowWindow(completion,SW_HIDE); }
    int n=editor_text(),pos=clamp(caret(),0,n);
    Analysis *a=analysis_input(mode,pos,pos);
    if (a) { if(mode==VC_PARAMS) a->result.start=-1; if (mode!=VC_IDLE) note(L"Analyzing C…"); schedule_analysis(a); }
}
static void display_choices(int pos,int rows) {
    if (!rows) { ShowWindow(completion,SW_HIDE); return; }
    POINT p={0}; SendMessageW(app->source,EM_POSFROMCHAR,(WPARAM)&p,pos);
    MapWindowPoints(app->source,frame,&p,1);
    int h=dip(min(24*rows+4,uiEditor_choices.h));
    SetWindowPos(completion,HWND_TOP,clamp(p.x,0,dip(fullWidth-uiEditor_choices.w)),p.y+h+dip(30)>dip(fullHeight)?p.y-h:p.y+dip(23),
        dip(uiEditor_choices.w),h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    SendMessageW(completion,LB_SETCURSEL,0,0);
}
static void damage_gutter(void) {
    RECT area={0,dip(uiEditor_gutter.y),dip(uiEditor_gutter.x+uiEditor_gutter.w+40),dip(ch)};
    InvalidateRect(canvas,&area,FALSE);
}
static void describe_choice(int);
static void take_problems(const Request *);
static void list_problems(void);
static void tell_problem(void);
static void start_safety(int stamp);
static int problemCount;
static void damage_badge(void) { RECT r={0,dip(34),dip(cw),dip(36+nav_height())}; InvalidateRect(canvas,&r,FALSE); }
static void semantic_result(int ok,Analysis *a) {
    CloseHandle(analysisThread); analysisThread=NULL;
    checkWait=(int)min(max(600,2*(GetTickCount64()-analysisBegan)),20000);
    Request *r=&a->result;
    int checks=r->mode==VC_CHECK || r->mode==VC_IDLE;
    if (r->tab==view && r->page==active && (checks?r->stamp==textVersion && ok:r->serial==revision)) {
        if (!ok) note(L"Compiler service unavailable. Local completions remain available.");
        else if (r->mode==VC_PARAMS) {
            if(caret()==r->pos && *r->message) note(r->message);
            else if(r->start<0) note(L"No parameter information available here");
        } else if (r->mode==VC_REFS) {
            SetWindowTextW(output,r->message); referencePage=active;
            showlog=1; arrange(); note(L"References in the current form   •   Double-click a match to navigate");
        } else if (checks) {
            int show=r->mode==VC_CHECK || (showlog && listed && listed!=-2);
            take_problems(r); highlight(); damage_gutter(); damage_badge();
            if(show) list_problems();
            if (r->mode==VC_CHECK) {
                showlog=1; arrange(); note(problemCount?L"Double-click a line to go there    •    F8  Next problem    •    Ctrl+.  Quick fix":L"No problems found");
            } else tell_problem();
            start_safety(r->stamp);
        } else if (r->mode==VC_DEFINITION) {
            if (r->line && r->target) {
                if(r->target!=view) switch_view(r->target);
                int at=max(0,row_start(r->line));
                SendMessageW(app->source,EM_SETSEL,at,at); SendMessageW(app->source,EM_SCROLLCARET,0,0);
            }
            note(r->line?r->message:L"No declaration found");
        } else if (r->mode==VC_INFO) note(r->message);
        else if (GetFocus()==app->source && caret()==r->pos && r->count) {
            completeStart=r->start;
            SendMessageW(completion,WM_SETREDRAW,FALSE,0);
            SendMessageW(completion,LB_RESETCONTENT,0,0);
            /* Described functions lead the list. The rest keeps its order. */
            int rows=0,n=editor_text(),from=clamp(r->start,0,n),typed=clamp(r->pos,from,n)-from;
            int member=from && (letter(from-1)=='.' || (from>1 && letter(from-1)=='>' && letter(from-2)=='-'));
            if(!member && typed && view!=2) for(size_t i=0;i<_countof(functionHelp) && rows<40;i++) if(fits_project(functionHelp[i].name) && !wcsncmp(functionHelp[i].name,codeText+from,typed)) {
                SendMessageW(completion,LB_ADDSTRING,0,(LPARAM)functionHelp[i].name); wcscpy_s(signatures[rows++],256,functionHelp[i].syntax);
            }
            int led=rows;
            for (int i=0;i<r->count && rows<128;i++) {
                if(led && function_help(r->choices[i]) && !wcsncmp(r->choices[i],codeText+from,typed)) continue;
                SendMessageW(completion,LB_ADDSTRING,0,(LPARAM)r->choices[i]);
                wcscpy(signatures[rows++],r->detail[i]);
            }
            SendMessageW(completion,WM_SETREDRAW,TRUE,0);
            semanticRows=rows; display_choices(r->pos,rows);
            describe_choice(0);
        }
    }
    free_analysis(a);
    if (pending) {
        Analysis *next=pending; pending=NULL;
        if (next->result.serial==revision || next->result.stamp==textVersion) schedule_analysis(next); else free_analysis(next);
    }
    SetTimer(frame,46,45000,NULL);
}
