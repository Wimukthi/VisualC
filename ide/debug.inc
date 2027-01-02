/* A private DbgEng client debugs only this build's App.exe. */
#include <initguid.h>
#include <dbgeng.h>
enum { DBG_NOTIFY=WM_APP+14, DBG_RESUME=1, DBG_STEP, DBG_INTO, DBG_END, DBG_PAUSE };
enum { DBG_LINES=2 }; /* Breakpoints moved to lines with code. */
static struct {
    HANDLE thread;
    volatile LONG request,paused;
    StopPoint points[64];
    int count,page,line;
    wchar_t folder[MAX_PATH],cwd[MAX_PATH],report[4096];
    int crashed,dropped; /* Breakpoints without any code to stop at. */
    DWORD exitCode; int exited;
} session;
/* Names for the exit codes and exceptions that C programs really produce. */
static PCWSTR fault_name(DWORD code) {
    switch(code) {
    case 0xC0000005: return L"Access violation";
    case 0xC0000094: return L"Integer division by zero";
    case 0xC00000FD: return L"Stack overflow";
    case 0xC0000374: return L"Heap corruption";
    case 0xC0000409: return L"Stack buffer overrun or abort";
    case 0xC000001D: return L"Illegal instruction";
    case 0xC000008C: return L"Array index out of bounds";
    case 0xC000008E: return L"Floating-point division by zero";
    case 0xC0000135: return L"A required DLL is missing";
    case 0xC000013A: return L"Interrupted";
    case 0x80000002: return L"Misaligned data access";
    case 0x80000003: return L"Breakpoint or failed assertion";
    case 0xE06D7363: return L"C++ exception";
    }
    return code>=0xC0000000?L"Unhandled exception":L"";
}
static void describe_exit(wchar_t *out,size_t n,DWORD code) {
    if(*fault_name(code)) swprintf_s(out,n,L"Application crashed: %s (0x%08lX)",fault_name(code),code);
    else if(code) swprintf_s(out,n,L"Application closed with exit code %ld",(long)code);
    else wcscpy_s(out,n,L"Application closed");
}
static int debugging(void) { return session.thread!=NULL; }
static void clear_breakpoints(void) { nbreak=0; }
static void toggle_breakpoint(void) {
    if (view!=1 || debugging()) { note(L"Set breakpoints in a form's C source before starting Debug."); return; }
    int n=breakpoint_row();
    int i=0;
    while (i<nbreak && (breaks[i].line!=n || breaks[i].page!=active)) i++;
    int remove=i<nbreak;
    if (remove) breaks[i]=breaks[--nbreak];
    else if (nbreak<64) breaks[nbreak++]=(StopPoint){active,n};
    wchar_t msg[128],file[40]; page_file(file,40,settings.kind,active,1);
    swprintf_s(msg,128,L"%s    •    Line %d    •    Breakpoint %s",file,n,remove?L"removed":L"set");
    note(msg); highlight();
}
static void debug_report(IDebugControl *ctrl,IDebugSymbols3 *sym) {
    ULONG type=0,processId=0,threadId=0,frameIndex=0;
    DEBUG_LAST_EVENT_INFO_EXCEPTION fault={0};
    int crashed=ctrl->lpVtbl->GetLastEventInformation(ctrl,&type,&processId,&threadId,&fault,sizeof fault,NULL,NULL,0,NULL)==S_OK &&
        type==DEBUG_EVENT_EXCEPTION && fault.ExceptionRecord.ExceptionCode!=0x80000003;
    DEBUG_STACK_FRAME stack[10]; ULONG size=0;
    session.page=-1; session.line=0;
    wcscpy(session.report,L"Paused    |    F5 Continue    F10 Step over    F11 Step into    Shift+F5 Stop\r\n");
    if(crashed) {
        const EXCEPTION_RECORD64 *e=&fault.ExceptionRecord;
        PCWSTR reason=fault_name(e->ExceptionCode);
        swprintf_s(session.report,4096,L"%s (0x%08lX) at %016llX",*reason?reason:L"Exception",e->ExceptionCode,e->ExceptionAddress);
        if(e->ExceptionCode==0xC0000005 && e->NumberParameters>1) {
            wchar_t detail[80];
            swprintf_s(detail,80,L", %s address %016llX",e->ExceptionInformation[0]==1?L"writing":e->ExceptionInformation[0]==8?L"executing":L"reading",e->ExceptionInformation[1]);
            wcsncat_s(session.report,4096,detail,_TRUNCATE);
        }
        wcsncat_s(session.report,4096,L"\r\n",_TRUNCATE);
    }
    session.crashed=crashed;
    ctrl->lpVtbl->GetStackTrace(ctrl,0,0,0,stack,10,&size);
    for (ULONG j=0;j<size;j++) {
        wchar_t file[512]={0},name[128]={0},row[256];
        ULONG ln=0;
        sym->lpVtbl->GetNameByOffsetWide(sym,stack[j].InstructionOffset,name,128,NULL,NULL);
        sym->lpVtbl->GetLineByOffsetWide(sym,stack[j].InstructionOffset,&ln,file,512,NULL,NULL);
        PCWSTR base=wcsrchr(file,L'\\'); base=base?base+1:file;
        int n=0;
        /* A fault often happens inside a system call. Show the handler. */
        if ((!j || (crashed && session.page<0)) && (buildSettings.kind?(n=!_wcsicmp(base,L"Main.c"))!=0:swscanf(base,L"Form%d.c",&n)==1) && n>0 && n<=buildCount) {
            session.page=n-1; session.line=(int)ln; frameIndex=j;
        }
        _snwprintf_s(row,256,_TRUNCATE,L"   %s     %.80s  %lu\r\n",name,base,ln);
        wcsncat_s(session.report,4096,row,_TRUNCATE);
    }
    if (size) sym->lpVtbl->SetScope(sym,stack[frameIndex].InstructionOffset,&stack[frameIndex],NULL,0);
    IDebugSymbolGroup2 *locals=NULL;
    if (SUCCEEDED(sym->lpVtbl->GetScopeSymbolGroup2(sym,DEBUG_SCOPE_GROUP_ALL,NULL,&locals))) {
        ULONG n=0; locals->lpVtbl->GetNumberSymbols(locals,&n);
        wcsncat_s(session.report,4096,L"Locals\r\n",_TRUNCATE);
        for (ULONG i=0;i<min(n,12);i++) {
            wchar_t key[80]={0},value[100]={0},row[188];
            locals->lpVtbl->GetSymbolNameWide(locals,i,key,80,NULL);
            locals->lpVtbl->GetSymbolValueTextWide(locals,i,value,100,NULL);
            _snwprintf_s(row,188,_TRUNCATE,L"    %.52s = %.64s\r\n",key,value);
            wcsncat_s(session.report,4096,row,_TRUNCATE);
        }
        locals->lpVtbl->Release(locals);
    }
}
static ULONG create_flags(void) { return DEBUG_ONLY_THIS_PROCESS|(buildSettings.kind?CREATE_NEW_CONSOLE:0); }
/* Keep debugger engine calls on the worker thread. A paused program can
   wait for a step or resume request without blocking the IDE message pump. */
static DWORD WINAPI debug_worker(void *unused) {
    (void)unused;
    IDebugClient4 *client=NULL; IDebugControl *ctrl=NULL; IDebugSymbols3 *sym=NULL;
    wchar_t exe[MAX_PATH+32];
    swprintf_s(exe,_countof(exe),L"\"%s\\App.exe\"",session.folder);
    static HMODULE engine;
    if(!engine) engine=LoadLibraryExW(L"dbgeng.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    FARPROC entry=engine?GetProcAddress(engine,"DebugCreate"):NULL;
    HRESULT (WINAPI *create)(REFIID,void **)=NULL;
    memcpy(&create,&entry,sizeof entry);
    HRESULT hr=create?create(&IID_IDebugClient4,(void **)&client):HRESULT_FROM_WIN32(ERROR_MOD_NOT_FOUND);
    if (FAILED(hr)) goto done;
    hr=client->lpVtbl->QueryInterface(client,&IID_IDebugControl,(void **)&ctrl);
    if (FAILED(hr)) goto done;
    hr=client->lpVtbl->QueryInterface(client,&IID_IDebugSymbols3,(void **)&sym);
    if (FAILED(hr)) goto done;
    sym->lpVtbl->SetSymbolPathWide(sym,session.folder);
    sym->lpVtbl->RemoveSymbolOptions(sym,0x4000);
    sym->lpVtbl->AddSymbolOptions(sym,0x10); /* SYMOPT_LOAD_LINES */
    ctrl->lpVtbl->AddEngineOptions(ctrl,DEBUG_ENGOPT_INITIAL_BREAK);
    /* Start in the project folder, like a normal run. */
    IDebugClient5 *modern=NULL;
    if(*session.cwd && SUCCEEDED(client->lpVtbl->QueryInterface(client,&IID_IDebugClient5,(void **)&modern))) {
        /* DEBUG_CREATE_PROCESS_OPTIONS. Some dbgeng.h versions omit it. */
        struct { ULONG create,engine,verifier,reserved; } how={create_flags(),0,0,0};
        hr=modern->lpVtbl->CreateProcess2Wide(modern,0,exe,&how,sizeof how,session.cwd,NULL);
        modern->lpVtbl->Release(modern);
    } else hr=client->lpVtbl->CreateProcessWide(client,0,exe,create_flags());
    if (FAILED(hr)) goto done;
    hr=ctrl->lpVtbl->WaitForEvent(ctrl,0,15000);
    if (hr!=S_OK) { if (hr==S_FALSE) hr=HRESULT_FROM_WIN32(ERROR_TIMEOUT); goto done; }
    ctrl->lpVtbl->SetCodeLevel(ctrl,DEBUG_LEVEL_SOURCE);
    sym->lpVtbl->Reload(sym,"/f App.exe");
    /* Blank lines, comments and declarations have no code. Try the lines
       below, as far as a function signature usually reaches. */
    int moved=0;
    for (int j=0;j<session.count;j++) {
        wchar_t file[MAX_PATH+48]; ULONG64 offset=0;
        int n=session.points[j].page+1,wanted=session.points[j].line;
        hr=E_FAIL;
        for(int ln=wanted;FAILED(hr) && ln<wanted+40;ln++) {
            wchar_t leaf[40]; page_file(leaf,40,buildSettings.kind,n-1,1);
            swprintf_s(file,_countof(file),L"%s\\F%d\\%s",session.folder,n,leaf);
            hr=sym->lpVtbl->GetOffsetByLineWide(sym,ln,file,&offset);
            if (FAILED(hr)) {
                wcscpy(file,leaf);
                hr=sym->lpVtbl->GetOffsetByLineWide(sym,ln,file,&offset);
            }
            /* The engine may already have picked a neighboring line. */
            ULONG real=(ULONG)ln;
            if(SUCCEEDED(hr) && SUCCEEDED(sym->lpVtbl->GetLineByOffset(sym,offset,&real,NULL,0,NULL,NULL)) && (int)real<wanted) hr=E_FAIL;
            if(SUCCEEDED(hr)) session.points[j].line=(int)real;
        }
        if (FAILED(hr)) { session.points[j].line=0; session.dropped++; continue; }
        moved+=session.points[j].line!=wanted;
        IDebugBreakpoint *bp=NULL;
        hr=ctrl->lpVtbl->AddBreakpoint(ctrl,DEBUG_BREAKPOINT_CODE,DEBUG_ANY_ID,&bp);
        if (FAILED(hr)) { session.dropped++; continue; }
        hr=bp->lpVtbl->SetOffset(bp,offset);
        if (SUCCEEDED(hr)) hr=bp->lpVtbl->AddFlags(bp,DEBUG_BREAKPOINT_ENABLED);
        bp->lpVtbl->Release(bp);
        if (FAILED(hr)) session.dropped++;
    }
    if(moved || session.dropped) PostMessageW(frame,DBG_NOTIFY,DBG_LINES,0);
    ULONG next=DEBUG_STATUS_GO;
    for (;;) {
        hr=ctrl->lpVtbl->SetExecutionStatus(ctrl,next);
        if (FAILED(hr)) break;
        for (;;) {
            if (session.request==DBG_END) goto done;
            if (InterlockedCompareExchange(&session.request,0,DBG_PAUSE)==DBG_PAUSE)
                ctrl->lpVtbl->SetInterrupt(ctrl,DEBUG_INTERRUPT_ACTIVE);
            hr=ctrl->lpVtbl->WaitForEvent(ctrl,0,100);
            if (hr!=S_FALSE) break;
        }
        ULONG status=0;
        ctrl->lpVtbl->GetExecutionStatus(ctrl,&status);
        if (status==DEBUG_STATUS_NO_DEBUGGEE) {
            ULONG code=0;
            session.exited=client->lpVtbl->GetExitCode(client,&code)==S_OK; session.exitCode=code;
            hr=S_OK; break;
        }
        if (FAILED(hr)) break;
        debug_report(ctrl,sym);
        InterlockedExchange(&session.paused,1);
        PostMessageW(frame,DBG_NOTIFY,1,0);
        while (!session.request) Sleep(15);
        LONG action=InterlockedExchange(&session.request,0);
        InterlockedExchange(&session.paused,0);
        if (action==DBG_END) break;
        next=action==DBG_STEP?DEBUG_STATUS_STEP_OVER:action==DBG_INTO?DEBUG_STATUS_STEP_INTO:DEBUG_STATUS_GO;
    }
done:
    if (sym) sym->lpVtbl->Release(sym);
    if (ctrl) ctrl->lpVtbl->Release(ctrl);
    if (client) {
        client->lpVtbl->EndSession(client,DEBUG_END_ACTIVE_TERMINATE);
        client->lpVtbl->Release(client);
    }
    PostMessageW(frame,DBG_NOTIFY,0,hr);
    return (DWORD)hr;
}
static void debug_notice(int paused,HRESULT result) {
    if(paused==DBG_LINES) {
        /* Breakpoints cannot change while the session runs, so the order matches. */
        int n=0;
        for(int i=0;i<nbreak && i<session.count;i++) if(session.points[i].line) breaks[n++]=session.points[i];
        nbreak=n; highlight(); redraw();
        note(session.dropped?L"Removed a breakpoint with no code at or below its line":L"Moved a breakpoint to the next line with code");
        return;
    }
    if (!paused) {
        if (session.thread) CloseHandle(session.thread);
        session.thread=NULL; session.paused=0;
        wchar_t msg[180];
        if (FAILED(result)) swprintf_s(msg,180,L"Debugger error 0x%08X",(unsigned)result);
        else if(session.exited) describe_exit(msg,180,session.exitCode);
        else wcscpy(msg,L"Debug session ended");
        note(msg); SetWindowTextW(output,msg); redraw(); highlight(); return;
    }
    if (session.page>=0 && session.page<forms) {
        goto_page(session.page,1); reveal_code();
        int offset=row_start(session.line);
        if (offset>=0) {
            SendMessageW(app->source,EM_SETSEL,offset,offset);
            SendMessageW(app->source,EM_SCROLLCARET,0,0);
        }
    }
    SetWindowTextW(output,session.report); showlog=1; arrange(); highlight();
    note(session.crashed?L"Stopped on an exception   •   See Output   |   Shift+F5 Stop":L"Paused   •   F5 Continue   |   F10 Step over   |   F11 Step into");
}
static void launch_debug(void) {
    ZeroMemory(&session,sizeof session);
    session.count=nbreak; memcpy(session.points,breaks,sizeof breaks);
    GetFullPathNameW(jobdir,MAX_PATH,session.folder,NULL);
    wcscpy(session.cwd,runFolder);
    session.thread=CreateThread(NULL,0,debug_worker,NULL,0,NULL);
    note(session.thread?L"Debugging   •   Trigger an event or use Debug → Pause":L"Debugger unavailable");
}
static void debug_action(int action) {
    if (debugging()) {
        if (action==DBG_END || session.paused || action==DBG_PAUSE) {
            InterlockedExchange(&session.request,action);
            note(action==DBG_END?L"Stopping debugger…":L"Debugging…");
        }
    } else if (!job && action==DBG_RESUME) {
        debugBuild=1; start_build(0); if (!job) debugBuild=0;
    }
}
