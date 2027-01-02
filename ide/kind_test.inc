/* Build a fresh project of every kind, then use the result. */
static int settle(void);
static void type_code(PCWSTR s);
static int build_now(void) {
    DWORD code=1;
    start_build(0);
    if(!job) return 0;
    WaitForSingleObject(job,120000); GetExitCodeThread(job,&code); CloseHandle(job); job=NULL; KillTimer(frame,42);
    if(code) {
        static wchar_t log[CAP]; wchar_t name[200]; swprintf_s(name,200,L"%s\\output.txt",jobdir);
        if(read_file(name,log)) _putws(log);
    }
    return !code;
}
/* Runs a program without a window and returns what it printed. With stop
   set, the program is asked to end like by Ctrl+C. */
static int run_text(PCWSTR words,int stop,char *out,size_t room,DWORD *code) {
    SECURITY_ATTRIBUTES inherit={sizeof inherit,NULL,TRUE}; HANDLE from,to; wchar_t line[400],file[200]; DWORD n; size_t used=0;
    if(!CreatePipe(&from,&to,&inherit,0)) return 0;
    SetHandleInformation(from,HANDLE_FLAG_INHERIT,0);
    built_file(file,200,&buildSettings,L".exe"); swprintf_s(line,400,L"\"%s\" %s",file,words);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi; si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW; si.hStdOutput=si.hStdError=to;
    int ok=CreateProcessW(file,line,NULL,NULL,TRUE,CREATE_NEW_CONSOLE,NULL,NULL,&si,&pi); CloseHandle(to);
    if(!ok) { CloseHandle(from); return 0; }
    if(stop) {
        Sleep(1500); FreeConsole(); SetConsoleCtrlHandler(NULL,TRUE);
        if(AttachConsole(pi.dwProcessId)) { GenerateConsoleCtrlEvent(CTRL_C_EVENT,0); Sleep(300); FreeConsole(); }
    }
    if(WaitForSingleObject(pi.hProcess,10000)!=WAIT_OBJECT_0) { TerminateProcess(pi.hProcess,99); WaitForSingleObject(pi.hProcess,2000); }
    while(used+1<room && ReadFile(from,out+used,(DWORD)(room-1-used),&n,NULL) && n) used+=n;
    out[used]=0; GetExitCodeProcess(pi.hProcess,code);
    CloseHandle(from); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return 1;
}
static BOOL CALLBACK console_seen(HWND w,LPARAM found) {
    wchar_t cls[40]; GetClassNameW(w,cls,40); DWORD id; GetWindowThreadProcessId(w,&id);
    struct { JOBOBJECT_BASIC_PROCESS_ID_LIST list; ULONG_PTR more[63]; } all={0};
    if(wcscmp(cls,L"ConsoleWindowClass") || !QueryInformationJobObject(childJob,JobObjectBasicProcessIdList,&all,sizeof all,NULL)) return TRUE;
    for(DWORD i=0;i<all.list.NumberOfProcessIdsInList;i++) if(all.list.ProcessIdList[i]==id) { *(HWND *)found=w; return FALSE; }
    return TRUE;
}
/* Starts what was built like F5 does, looks at its window and stops it. */
static int window_run(PCWSTR picture,int wait) {
    wchar_t file[200]; HWND w=NULL;
    *runFolder=0; built_file(file,200,&buildSettings,L".exe"); launch_build(file);
    if(!child) return 0;
    Sleep((DWORD)wait);
    /* Exit codes show after the program, so its window stays open. */
    int ok=running(); EnumWindows(console_seen,(LPARAM)&w); ok=ok && w;
    if(w) { SetWindowPos(w,HWND_TOP,40,40,dip(900),dip(360),SWP_SHOWWINDOW); Sleep(300); preview(w,picture); }
    stop_child(); KillTimer(frame,48);
    if(WaitForSingleObject(child,8000)==WAIT_TIMEOUT) { ok=0; TerminateJobObject(childJob,1); }
    CloseHandle(child); child=NULL; KillTimer(frame,43); return ok;
}
static int kind_test(void) {
    static char text[4000]; DWORD code=0; wchar_t base[MAX_PATH],file[200];
    HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(113),frame,new_dialog);
    if(!w) return 320;
    for(int i=0;i<KINDS;i++) {
        SendDlgItemMessageW(w,701,LB_SETCURSEL,(WPARAM)i,0); SendMessageW(w,WM_COMMAND,MAKEWPARAM(701,LBN_SELCHANGE),0);
        GetDlgItemTextW(w,704,file,200); if(wcscmp(file,projectKinds[i].start)) return 321;
        if(i==KIND_CONSOLE) preview(w,L"build\\newproject.bgra");
    }
    DestroyWindow(w);
    SetWindowPos(frame,NULL,20,20,dip(1240),dip(780),SWP_NOZORDER);
    for(int kind=KIND_CONSOLE;kind<KINDS;kind++) {
        PCWSTR name=projectKinds[kind].start;
        dirty=0; if(!new_project(kind,name)) return 322;
        if(view!=1 || enabled(DESIGN) || enabled(ADDFORM) || enabled(DEBUGRUN)!=runnable(kind)) return 323;
        switch_view(0); if(view!=1) return 324;
        RedrawWindow(frame,NULL,NULL,RDW_UPDATENOW|RDW_ALLCHILDREN); int wrong=stale_pixels(); if(wrong>200) { wprintf(L"%d stale pixels in kind %d\n",wrong,kind); return 325; }
        /* The example has no mistakes in either file, also for the live check. */
        if(!settle() || problemCount) { if(problemCount) _putws(problems[0].text); return 326; }
        switch_view(2); if(!settle() || problemCount) { if(problemCount) _putws(problems[0].text); return 327; }
        switch_view(1);
        if(kind==KIND_SERVICE) { refresh_navigation(); preview(frame,L"build\\service.bgra"); }
        /* Saving keeps the kind, and the older form header stays as it was. */
        GetFullPathNameW(jobdir,MAX_PATH,base,NULL); CreateDirectoryW(base,NULL); wcscat(base,L"\\kind.visualc");
        if(!store_page() || !write_project(base)) return 328;
        new_click(app); if(plain() || !enabled(DESIGN) || view) return 329;
        load_project(base); if(settings.kind!=kind || wcscmp(settings.name,name) || view!=1) return 330;
        if(!build_now()) return 331;
        built_file(file,200,&buildSettings,projectKinds[kind].ext);
        if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) return 332;
        if(kind==KIND_CONSOLE) {
            if(!run_text(L"one \"two three\"",0,text,sizeof text,&code) || code || strcmp(text,"Hello, world!\r\nArgument 1: one\r\nArgument 2: two three\r\n")) { puts(text); return 333; }
            if(!window_run(L"build\\console.bgra",1500)) return 342;
            /* A breakpoint stops in Main.c. */
            breaks[0]=(StopPoint){0,6}; nbreak=1; debug_action(DBG_RESUME);
            if(!job || WaitForSingleObject(job,60000)!=WAIT_OBJECT_0) return 343;
            poll_build();
            if(wait_debug(30000)!=1 || session.page || session.line!=6) { wprintf(L"%d %d\n",session.page,session.line); return 343; }
            debug_action(DBG_END); wait_debug(5000); clear_breakpoints(); showlog=0; arrange();
        } else if(kind==KIND_DLL) {
            HMODULE dll=LoadLibraryW(file); int (*sum)(int,int)=NULL; FARPROC entry=dll?GetProcAddress(dll,"Add"):NULL;
            memcpy(&sum,&entry,sizeof entry); int ok=sum && sum(20,22)==42; if(dll) FreeLibrary(dll);
            if(!ok) return 334;
            built_file(file,200,&buildSettings,L".lib"); if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) return 335;
        } else if(kind==KIND_SERVICE) {
            if(!run_text(L"",1,text,sizeof text,&code) || code || !strstr(text,"Started.") || !strstr(text,"Stopped.")) { puts(text); return 336; }
            if(!window_run(L"build\\service-run.bgra",7000)) return 344;
            if(!run_text(L"nonsense",0,text,sizeof text,&code) || code!=2) return 337;
        }
    }
    /* The built-in functions work without a form, as does a second source. */
    dirty=0; new_project(KIND_CONSOLE,L"Functions"); type_code(L"#include \"Main.h\"\r\n#include \"vc.h\"\r\n#include <stdio.h>\r\nint twice(int);\r\nint wmain(int count, wchar_t **words)\r\n{\r\n    printf(\"%ls %d\", Concat(UCase(words[1]), Format(2.5, L\"0.00\")), twice(count));\r\n    return 7;\r\n}\r\n");
    if(!add_extra(L"twice.c")) return 338;
    type_code(L"#include \"Main.h\"\r\nint twice(int n) { return 2 * n; }\r\n"); switch_view(1);
    if(add_extra(L"main.h") || !fits_project(L"MsgBox") || fits_project(L"ui_text")) return 339;
    if(!build_now()) return 340;
    if(!run_text(L"abc",0,text,sizeof text,&code) || code!=7 || strcmp(text,"ABC2.50 4")) { puts(text); return 341; }
    dirty=0; new_click(app); return 0;
}
