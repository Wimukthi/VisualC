/* A private DbgEng client debugs only this build's App.exe. */
#include <initguid.h>
#include <dbgeng.h>
enum { DBG_NOTIFY=WM_APP+14, DBG_RESUME=1, DBG_STEP, DBG_INTO, DBG_END, DBG_PAUSE };
typedef struct { int page,line; } StopPoint;
static StopPoint breaks[64];
static int nbreak;
static struct {
    HANDLE thread;
    volatile LONG request,paused;
    StopPoint points[64];
    int count,page,line;
    wchar_t folder[MAX_PATH],report[4096];
} session;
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
    wchar_t msg[128];
    swprintf_s(msg,128,L"Form%d.c    •    Line %d    •    Breakpoint %s",active+1,n,remove?L"removed":L"set");
    note(msg); highlight();
}
static void debug_report(IDebugControl *ctrl,IDebugSymbols3 *sym) {
    DEBUG_STACK_FRAME stack[10]; ULONG size=0;
    session.page=-1; session.line=0;
    wcscpy(session.report,L"Paused    |    F5 Continue    F10 Step over    F11 Step into    Shift+F5 Stop\r\n");
    ctrl->lpVtbl->GetStackTrace(ctrl,0,0,0,stack,10,&size);
    for (ULONG j=0;j<size;j++) {
        wchar_t file[512]={0},name[128]={0},row[256];
        ULONG ln=0;
        sym->lpVtbl->GetNameByOffsetWide(sym,stack[j].InstructionOffset,name,128,NULL,NULL);
        sym->lpVtbl->GetLineByOffsetWide(sym,stack[j].InstructionOffset,&ln,file,512,NULL,NULL);
        PCWSTR base=wcsrchr(file,L'\\'); base=base?base+1:file;
        int n=0;
        if (!j && swscanf(base,L"Form%d.c",&n)==1 && n>0 && n<=buildCount) {
            session.page=n-1; session.line=(int)ln;
        }
        _snwprintf_s(row,256,_TRUNCATE,L"   %s     %.80s  %lu\r\n",name,base,ln);
        wcscat_s(session.report,4096,row);
    }
    if (size) sym->lpVtbl->SetScope(sym,stack[0].InstructionOffset,&stack[0],NULL,0);
    IDebugSymbolGroup2 *locals=NULL;
    if (SUCCEEDED(sym->lpVtbl->GetScopeSymbolGroup2(sym,DEBUG_SCOPE_GROUP_ALL,NULL,&locals))) {
        ULONG n=0; locals->lpVtbl->GetNumberSymbols(locals,&n);
        wcscat_s(session.report,4096,L"Locals\r\n");
        for (ULONG i=0;i<min(n,12);i++) {
            wchar_t key[80]={0},value[100]={0},row[188];
            locals->lpVtbl->GetSymbolNameWide(locals,i,key,80,NULL);
            locals->lpVtbl->GetSymbolValueTextWide(locals,i,value,100,NULL);
            _snwprintf_s(row,188,_TRUNCATE,L"    %.52s = %.64s\r\n",key,value);
            wcscat_s(session.report,4096,row);
        }
        locals->lpVtbl->Release(locals);
    }
}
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
    hr=client->lpVtbl->CreateProcessWide(client,0,exe,DEBUG_ONLY_THIS_PROCESS);
    if (FAILED(hr)) goto done;
    hr=ctrl->lpVtbl->WaitForEvent(ctrl,0,15000);
    if (hr!=S_OK) { if (hr==S_FALSE) hr=HRESULT_FROM_WIN32(ERROR_TIMEOUT); goto done; }
    ctrl->lpVtbl->SetCodeLevel(ctrl,DEBUG_LEVEL_SOURCE);
    sym->lpVtbl->Reload(sym,"/f App.exe");
    for (int j=0;j<session.count;j++) {
        wchar_t file[MAX_PATH+48]; ULONG64 offset=0;
        int n=session.points[j].page+1;
        swprintf_s(file,_countof(file),L"%s\\F%d\\Form%d.c",session.folder,n,n);
        hr=sym->lpVtbl->GetOffsetByLineWide(sym,session.points[j].line,file,&offset);
        if (FAILED(hr)) {
            swprintf_s(file,_countof(file),L"Form%d.c",n);
            hr=sym->lpVtbl->GetOffsetByLineWide(sym,session.points[j].line,file,&offset);
        }
        if (FAILED(hr)) goto done;
        IDebugBreakpoint *bp=NULL;
        hr=ctrl->lpVtbl->AddBreakpoint(ctrl,DEBUG_BREAKPOINT_CODE,DEBUG_ANY_ID,&bp);
        if (FAILED(hr)) goto done;
        hr=bp->lpVtbl->SetOffset(bp,offset);
        if (SUCCEEDED(hr)) hr=bp->lpVtbl->AddFlags(bp,DEBUG_BREAKPOINT_ENABLED);
        bp->lpVtbl->Release(bp);
        if (FAILED(hr)) goto done;
    }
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
        if (status==DEBUG_STATUS_NO_DEBUGGEE) { hr=S_OK; break; }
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
    if (!paused) {
        if (session.thread) CloseHandle(session.thread);
        session.thread=NULL; session.paused=0;
        wchar_t msg[180];
        if (FAILED(result)) swprintf_s(msg,180,L"Debugger error 0x%08X. Check the selected lines contain executable code.",(unsigned)result);
        else wcscpy(msg,L"Debug session ended");
        note(msg); SetWindowTextW(output,msg); redraw(); highlight(); return;
    }
    if (session.page>=0 && session.page<forms) {
        goto_page(session.page,1); reveal_code();
        int offset=(int)SendMessageW(app->source,EM_LINEINDEX,session.line-1,0);
        if (offset>=0) {
            SendMessageW(app->source,EM_SETSEL,offset,offset);
            SendMessageW(app->source,EM_SCROLLCARET,0,0);
        }
    }
    SetWindowTextW(output,session.report); showlog=1; arrange(); highlight();
    note(L"Paused   •   F5 Continue   |   F10 Step over   |   F11 Step into");
}
static void launch_debug(void) {
    ZeroMemory(&session,sizeof session);
    session.count=nbreak; memcpy(session.points,breaks,sizeof breaks);
    GetFullPathNameW(jobdir,MAX_PATH,session.folder,NULL);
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
