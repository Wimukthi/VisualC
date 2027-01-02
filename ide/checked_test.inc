/* Programs with a mistake stop at its line. The mistakes hide behind
   volatile values, so only a running program shows them. */
static int mistake_run(int kind,PCWSTR code,PCWSTR helper) {
    dirty=0; new_project(kind,L"Mistake"); type_code(code);
    if(helper) {
        if(!add_extra(L"helper.c")) return 0;
        type_code(helper); flush_extra(); switch_view(1);
    }
    run_click(app); if(!job || debugBuild!=2 || WaitForSingleObject(job,120000)!=WAIT_OBJECT_0) return 0;
    poll_build(); if(!child) { static wchar_t log[6000]; GetWindowTextW(output,log,6000); _putws(log); return 0; }
    for(int i=0;i<400;i++) { if(show_mistake()) { PostMessageW(frame,WM_NULL,0,0); return 1; } Sleep(25); }
    return 0;
}
static void end_mistake(void) {
    if(running()) { if(childJob) TerminateJobObject(childJob,1); else TerminateProcess(child,1); WaitForSingleObject(child,5000); }
    if(child) CloseHandle(child); child=NULL; KillTimer(frame,43);
}
static int checked_test(void) {
    static wchar_t text[9000]; wchar_t bin[MAX_PATH+40]; if(!checker_ready(bin,MAX_PATH+40)) { _putws(L"No checker in this compiler"); return 0; }
    if(!mistake_run(KIND_CONSOLE,L"#include <stdio.h>\r\n#include <stdlib.h>\r\nint main(void) {\r\n    volatile int count = 6;\r\n    int *list = malloc(5 * sizeof *list);\r\n    if (!list) return 1;\r\n    for (int i = 0; i < count; i++)\r\n        list[i] = i * i;\r\n    printf(\"%d\\n\", list[2]);\r\n    free(list);\r\n    return 0;\r\n}\r\n",NULL)) { end_mistake(); return 410; }
    GetWindowTextW(output,text,9000); end_mistake();
    if(!wcsstr(text,L"past the end") || !wcsstr(text,L"Main.c, line 8") || !wcsstr(text,L"line 5 of Main.c") || !wcsstr(text,L"20 bytes")) { _putws(text); return 411; }
    if(row_start(8)>caret() || row_start(9)<=caret() || view!=1) return 412;
    settle_safety(); arrange(); SendMessageW(output,EM_SETSEL,0,0); highlight(); preview(frame,L"build\\mistake.bgra");
    /* The mistake is in another file. */
    if(!mistake_run(KIND_CONSOLE,L"#include <stdio.h>\r\nint helper(int);\r\nint main(void) {\r\n    printf(\"%d\\n\", helper(1));\r\n    return 0;\r\n}\r\n",
        L"#include <stdlib.h>\r\nint helper(int n) {\r\n    volatile int *p = malloc(8);\r\n    free((void *)p);\r\n    return p[n];\r\n}\r\n")) { end_mistake(); return 413; }
    GetWindowTextW(output,text,9000); end_mistake();
    if(!wcsstr(text,L"already given back") || !wcsstr(text,L"helper.c, line 5") || !wcsstr(text,L"line 4 of helper.c") || view!=3) { _putws(text); return 414; }
    if(!mistake_run(KIND_CONSOLE,L"int main(void) {\r\n    int *volatile p = 0;\r\n    *p = 4;\r\n    return 0;\r\n}\r\n",NULL)) { end_mistake(); return 415; }
    GetWindowTextW(output,text,9000); end_mistake();
    if(!wcsstr(text,L"does not exist") || !wcsstr(text,L"Main.c, line 3")) { _putws(text); return 416; }
    /* A program for others carries none of this. */
    start_build(0); if(!job) return 417; WaitForSingleObject(job,120000); buildOnly=0; DWORD code=1; GetExitCodeThread(job,&code); CloseHandle(job); job=NULL; KillTimer(frame,42); cached=0;
    wchar_t name[200]; swprintf_s(name,200,L"%s\\units.rsp",jobdir); if(code || !read_file(name,text) || wcsstr(text,L"sanitize")) return 418;
    showlog=0; arrange(); return 0;
}
