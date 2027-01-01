/* The IDE is an ordinary collection of source files. Keep only the selected
   file in the editor. Save via a sibling temp file and guard external edits. */
static const wchar_t *host_files[]={
 L"ide\\Main.form",L"ide\\Main.c",L"ide\\state.h",L"ide\\self.inc",L"ide\\project.inc",
 L"ide\\workspace.inc",L"ide\\shell.inc",L"ide\\dock.inc",L"ide\\canvas.inc",
 L"ide\\paint.inc",L"ide\\icons.inc",L"ide\\settings.inc",L"ide\\editor.inc",
 L"ide\\folding.inc",L"ide\\find.inc",L"ide\\semantic.inc",L"ide\\debug.inc",
 L"ide\\update.inc",L"ide\\test.inc",L"ide\\visual_test.inc",L"runtime.c",L"controls.inc",
 L"theme.inc",L"installed.inc",L"build.c",L"build.h",L"bootstrap.c",L"binding.c",
 L"activex.c",L"native\\service.c",L"native\\service.h",L"native\\clang.def",
 L"native\\sqlite.def",L"native\\sqlite.h",L"version.h",L"assets\\VisualC.rc",
 L"assets\\manifest.rc",L"visualc.manifest",L"compiler.cmd",L"compile.cmd",
 L"toolchain.cmd",L"bootstrap.cmd",L"check.cmd"
};
#define HOST_COUNT ((int)_countof(host_files))
static int hostTop;
static FILETIME hostStamp;
static wchar_t hostDir[80];
static char hostTarget[48];
static int hostLaunch;
static int valid_host_form(const Design *d) {
    int code=0,status=0;
    for(int i=0;i<d->count;i++) {
        const Widget *a=d->controls+i;
        if(!wcscmp(a->name,L"source") && !wcscmp(a->kind,L"Edit")) code++;
        if(!wcscmp(a->name,L"status") && !wcscmp(a->kind,L"Label")) status++;
    }
    return code==1 && status==1;
}
static int host_save(void) {
    if(!dirty) return 1;
    if(job) { note(L"Wait for the self-build to finish before saving"); return 0; }
    WIN32_FILE_ATTRIBUTE_DATA data;
    if(!GetFileAttributesExW(path,GetFileExInfoStandard,&data) ||
       CompareFileTime(&hostStamp,&data.ftLastWriteTime)!=0) {
        note(L"Source changed on disk. Copy your edits and reopen the file."); return 0;
    }
    if(!hostFile && !valid_host_form(&doc)) {
        note(L"VisualC requires the source Edit and status Label. Undo the rename or deletion."); return 0;
    }
    capture_source();
    PCWSTR contents=hostFile?source[0]:serialize_page(&doc);
    wchar_t tmp[MAX_PATH+32]; swprintf_s(tmp,_countof(tmp),L"%s.%lu.tmp",path,GetCurrentProcessId());
    if(!write_file(tmp,contents) || !MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        note(L"Could not save IDE source"); return 0;
    }
    if(GetFileAttributesExW(path,GetFileExInfoStandard,&data)) hostStamp=data.ftLastWriteTime;
    dirty=0; title(); note(L"VisualC source saved"); return 1;
}
static void host_open(int file) {
    if(file<0 || file>=HOST_COUNT || file==hostFile) return;
    if(!can_close(app)) return;
    static wchar_t text[CAP],layout[CAP];
    static Design shell;
    wchar_t absolute[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA data;
    if(GetFullPathNameW(host_files[file],MAX_PATH,absolute,NULL)>=MAX_PATH ||
       !GetFileAttributesExW(absolute,GetFileExInfoStandard,&data) || !read_file(absolute,text)) {
        note(L"Missing or oversized IDE source file"); return;
    }
    if(!hostFile || hostFile<0 || !file) {
        if(!read_file(host_files[0],layout) || !parse(layout,&shell) || !valid_host_form(&shell)) {
            note(L"VisualC form is invalid or missing"); return;
        }
        doc=shell;
    }
    clear_breakpoints(); clear_stack(undo,&nu); clear_stack(redo,&nr);
    hostStamp=data.ftLastWriteTime; hostFile=file;
    if(hostFile<hostTop || hostFile>=hostTop+max(1,(fullHeight-196)/26)) hostTop=max(0,hostFile-2);
    hidden[PROJECT]=0;
    wcscpy(path,absolute); active=0; forms=first=1; dirty=0; tool=-1; view=0;
    settings=(Settings){0,1,L"VisualC",0,0,0,0,1};
    wcscpy(source[0],text); *source[1]=0;
    reference_reset(); sync_props(); set_view(file!=0); title();
    note(L"VisualC source    •    Ctrl+S save    •    F5 build and launch a new IDE    •    Ctrl+PgDn next file");
}
void open_self(void) { host_open(1); }
static void host_build(int launch) {
    if(job || debugging() || (child && WaitForSingleObject(child,0)==WAIT_TIMEOUT)) {
        note(L"Close the previous child window before rebuilding"); return;
    }
    if(!host_save()) return;
    if(child) { CloseHandle(child); child=NULL; }
    hostLaunch=launch;
    sprintf(hostTarget,"host%lu",GetCurrentProcessId());
    swprintf_s(hostDir,80,L"build\\%hs",hostTarget);
    start_build(3);
}
static void host_finished(DWORD result) {
    static wchar_t log[CAP];
    wchar_t logpath[128]; swprintf_s(logpath,128,L"%s\\build.log",hostDir);
    showlog=1; arrange();
    if(!read_file(logpath,log) || !*log) wcscpy(log,result?L"Self-build failed. Check the source and compiler.":L"Self-build succeeded.");
    SetWindowTextW(output,log);
    if(result) { note(L"VisualC build failed. See Output."); return; }
    wchar_t exe[160]; swprintf_s(exe,160,L"%s\\VisualC.exe",hostDir);
    if(!hostLaunch) { note(exe); return; }
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    wchar_t args[200]; swprintf_s(args,200,L"\"%s\" --self",exe);
    if(!CreateProcessW(exe,args,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)) { note(L"Could not launch the rebuilt IDE"); return; }
    CloseHandle(pi.hThread); child=pi.hProcess; SetTimer(frame,43,300,NULL);
    note(L"Rebuilt VisualC launched    •    Close the child before running again");
}
