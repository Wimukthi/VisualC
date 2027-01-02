/* Mistakes with memory: each one is found at its place, explained, and the
   repairs leave code without warnings. Sound code stays quiet. */
static int settle_safety(void) {
    ULONGLONG end=GetTickCount64()+40000; MSG m;
    wchar_t clang[MAX_PATH]; if(!settle()) return 0;
    if(!clang_path(clang)) return 1; /* Only the bundled compiler can check. */
    while(GetTickCount64()<end && (safetyThread || safetyStamp!=textVersion)) {
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        Sleep(5);
    }
    return safetyStamp==textVersion;
}
static int tell_all(int code) {
    wprintf(L"Thread %d, stamps %d %d %d\n",safetyThread!=NULL,safetyStamp,problemStamp,textVersion);
    for(int j=0;j<problemCount;j++) wprintf(L"%d: %s\n",problems[j].line,problems[j].text);
    return code;
}
static int safety_test(void) {
    wchar_t clang[MAX_PATH]; if(!clang_path(clang)) { _putws(L"No memory check in this compiler"); return 0; }
    static const struct { PCWSTR code,words; int line; PCWSTR fixed; } cases[]={
        {L"int f(void) {\r\n    int a[5];\r\n    for (int i = 0; i <= 5; i++)\r\n        a[i] = i;\r\n    return a[0];\r\n}\r\n",L"goes past the end of a",5,L"i < 5"},
        {L"int f(void) {\r\n    int *p = malloc(4);\r\n    if (!p) return 0;\r\n    *p = 1;\r\n    free(p);\r\n    return *p;\r\n}\r\n",L"given back in line 6",7,NULL},
        {L"void f(void) {\r\n    int *p = malloc(4);\r\n    if (p) *p = 1;\r\n}\r\n",L"The memory for p is never given back",3,L"free(p);\r}"},
        {L"void f(char *p) {\r\n    free(p);\r\n    free(p);\r\n}\r\n",L"already given back in line 3",4,NULL},
        {L"void f(void) {\r\n    int *p = malloc(4);\r\n    *p = 1;\r\n    free(p);\r\n}\r\n",L"p can be NULL here",4,L"malloc(4);\r    if (!p) return;"},
        {L"void f(const wchar_t *name) {\r\n    wchar_t s[8];\r\n    wcscpy(s, name);\r\n    _putws(s);\r\n}\r\n",L"may be longer than the array",4,NULL},
        {L"void f(void) {\r\n    wchar_t s[8];\r\n    swprintf(s, 40, L\"%ls\", L\"abc\");\r\n    _putws(s);\r\n}\r\n",L"size is larger than the array",4,L"swprintf(s, sizeof s / sizeof *s, L"},
        {L"void f(void) {\r\n    FILE *in = fopen(\"a\", \"r\");\r\n    if (in) fgetc(in);\r\n}\r\n",L"file is never closed",3,NULL},
    };
    dirty=0; new_click(app); switch_view(1);
    for(int i=0;i<(int)_countof(cases);i++) {
        static wchar_t whole[1400]; swprintf_s(whole,1400,L"#include <%s>\r\n%s",i==7?L"stdio.h":i>4?L"wchar.h":L"stdlib.h",cases[i].code);
        type_code(whole); if(!settle_safety()) { wprintf(L"Case %d: thread %d, stamps %d %d %d, page %d %d\n",i,safetyThread!=NULL,safetyStamp,problemStamp,textVersion,problemPage,active); for(int j=0;j<problemCount;j++) wprintf(L"%d: %s\n",problems[j].line,problems[j].text); return 400; }
        int hit=-1; for(int j=0;j<problemCount;j++) if(wcsstr(problems[j].text,cases[i].words)) hit=j;
        if(hit<0 || problems[hit].line!=cases[i].line || !explain_problem(problems+hit)) { wprintf(L"Case %d, %d problems\n",i,problemCount); for(int j=0;j<problemCount;j++) wprintf(L"%d: %s\n",problems[j].line,problems[j].text); return 401; }
        if(!cases[i].fixed) continue;
        if(!problems[hit].fixable) { wprintf(L"Case %d has no repair\n",i); return 402; }
        go_problem(hit); fix_problem(); editor_text();
        if(!wcsstr(codeText,cases[i].fixed)) { wprintf(L"Case %d: %s\n",i,codeText); return 403; }
        if(!settle_safety() || problemCount) { wprintf(L"Case %d, after the repair: %s\n",i,problemCount?problems[0].text:L""); return 404; }
    }
    /* With the built-in functions, CopyText replaces wcscpy. */
    type_code(L"#include \"Main.ui.h\"\r\n#include \"vc.h\"\r\n#include <wchar.h>\r\nvoid f(const wchar_t *name) {\r\n    wchar_t s[8];\r\n    wcscpy(s, name);\r\n    MsgBox(s);\r\n}\r\n");
    if(!settle_safety() || problemCount!=1) return tell_all(405);
    go_problem(0); fix_problem(); editor_text(); if(!wcsstr(codeText,L"    CopyText(s, name);") || !settle_safety() || problemCount) return tell_all(406);
    /* Programs that are fine stay without a single remark. */
    static const PCWSTR sound[]={L"Counter\\functions.c",L"Counter\\widgets.c"};
    for(int i=0;i<2;i++) {
        static wchar_t big[CAP]; if(!read_file(sound[i],big)) return 407;
        type_code(big); settle_safety();
        for(int j=0;j<problemCount;j++) if(problems[j].safety) { wprintf(L"%s %d: %s\n",sound[i],problems[j].line,problems[j].text); return 408; }
    }
    type_code(L"#include \"Main.ui.h\"\r\n#include <stdlib.h>\r\n#include <wchar.h>\r\n\r\nint total(const int *list, int n) {\r\n    int sum;\r\n    for (int i = 0; i < n; i++) sum += list[i];\r\n    return sum;\r\n}\r\n\r\nvoid scores(void) {\r\n    int *list = malloc(5 * sizeof *list);\r\n    for (int i = 0; i <= 5; i++)\r\n        list[i] = i * 10;\r\n    total(list, 5);\r\n}\r\n");
    settle_safety(); showlog=1; list_problems(); arrange(); SendMessageW(output,EM_SETSEL,0,0); refresh_navigation(); preview(frame,L"build\\safety.bgra"); showlog=0; arrange();
    return problemCount>1?0:tell_all(409);
}
