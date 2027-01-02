/* The kinds of project, what each one starts with and the window that
   offers them. Kinds other than the first have no forms. Their main source
   is Main.c and its header is Main.h. */
static const struct ProjectKind { PCWSTR caption,start,ext,filter,about,code,header; } projectKinds[KINDS]={
    {L"Windowed program",L"Application",L".exe",L"Windows application\0*.exe\0",
     L"A program with its own windows. Draw the form, place buttons and lists on it and write what happens when someone uses them.\r\n\r\nChoose this for tools, forms, small games and everything people click on.",L"",L""},
    {L"Console program",L"ConsoleApp",L".exe",L"Console program\0*.exe\0",
     L"A program for the terminal. It reads and writes text and starts in the main function, as in every C book.\r\n\r\nChoose this to learn C, for command line tools and for jobs that run from scripts.",
     L"#include \"Main.h\"\r\n#include <stdio.h>\r\n\r\nint main(int argc, char *argv[])\r\n{\r\n    printf(\"Hello, world!\\n\");\r\n\r\n    /* Words that follow the program name on the command line. */\r\n    for (int i = 1; i < argc; i++) {\r\n        printf(\"Argument %d: %s\\n\", i, argv[i]);\r\n    }\r\n    return 0;\r\n}\r\n",
     L"#pragma once\r\n\r\n/* Declare here what several source files of the project share. */\r\n"},
    {L"DLL",L"MyLibrary",L".dll",L"DLL\0*.dll\0",
     L"A library of functions that other programs load while they run. Programs in C, C++, C#, Python and many other languages can call it.\r\n\r\nExport saves the DLL together with its header and its import library. A DLL cannot run on its own.",
     L"#define BUILDING_LIBRARY\r\n#include \"Main.h\"\r\n\r\nint Add(int a, int b)\r\n{\r\n    return a + b;\r\n}\r\n",
     L"#pragma once\r\n\r\n/* Programs that use the library include this file. Write LIBRARY_API in\r\n   front of every function they may call. */\r\n#ifdef BUILDING_LIBRARY\r\n#define LIBRARY_API __declspec(dllexport)\r\n#else\r\n#define LIBRARY_API __declspec(dllimport)\r\n#endif\r\n\r\n#ifdef __cplusplus\r\nextern \"C\" {\r\n#endif\r\n\r\nLIBRARY_API int Add(int a, int b);\r\n\r\n#ifdef __cplusplus\r\n}\r\n#endif\r\n"},
    {L"Windows service",L"MyService",L".exe",L"Windows service\0*.exe\0",
     L"A program that works in the background from the moment Windows starts, even when nobody is signed in.\r\n\r\nF5 runs it as a test in a console window. The finished program installs itself with the word install.",
     L"#include \"Main.h\"\r\n#include \"winservice.h\"\r\n\r\n/* Runs while the service is active. ServiceWait returns 0 when Windows\r\n   asks the service to stop. */\r\nvoid Service_Run(void)\r\n{\r\n    ServiceLog(L\"Started.\");\r\n    while (ServiceWait(5)) {\r\n        /* Do the work here. This part runs every five seconds. */\r\n        if (ServiceTesting()) ServiceLog(L\"Working...\");\r\n    }\r\n    ServiceLog(L\"Stopped.\");\r\n}\r\n",
     L"#pragma once\r\n\r\n/* Declare here what several source files of the project share. */\r\n"},
    {L"Static library",L"StaticLibrary",L".lib",L"Static library\0*.lib\0",
     L"Functions that become part of other C and C++ programs when those are built. The finished program needs no further file.\r\n\r\nExport saves the library together with its header. A library cannot run on its own.",
     L"#include \"Main.h\"\r\n\r\nint Add(int a, int b)\r\n{\r\n    return a + b;\r\n}\r\n",
     L"#pragma once\r\n\r\n/* Programs that use the library include this file. */\r\n#ifdef __cplusplus\r\nextern \"C\" {\r\n#endif\r\n\r\nint Add(int a, int b);\r\n\r\n#ifdef __cplusplus\r\n}\r\n#endif\r\n"}
};
static int plain(void) { return hostFile<0 && settings.kind!=KIND_WINDOW; }
static int runnable(int kind) { return kind!=KIND_DLL && kind!=KIND_LIBRARY; }
/* The ui_ functions need a form. */
static int fits_project(PCWSTR function) { return !plain() || wcsncmp(function,L"ui_",3); }
/* What the editor calls a source of a form: its code is 1, its header 2. */
static void page_file(wchar_t *out,size_t n,int kind,int page,int part) {
    if(kind) wcscpy_s(out,n,part==1?L"Main.c":L"Main.h");
    else if(part==1) swprintf_s(out,n,L"Form%d.c",page+1);
    else wcscpy_s(out,n,L"state.h");
}
/* The finished file of a build in the work folder. */
static void built_file(wchar_t *out,size_t n,const Settings *s,PCWSTR ext) {
    swprintf_s(out,n,L"%s\\%s%s",jobdir,s->kind==KIND_DLL?s->name:L"App",ext);
}
static void reset_view(void);
static int new_project(int kind,PCWSTR name) {
    if(!can_close(app)) return 0;
    Document *one=calloc(1,sizeof *pages);
    if(!one) return 0;
    reference_reset();
    hostFile=-1; release_pages(pages,forms); pages=one;
    release_extras(extras,extraCount); extras=NULL; extraCount=0; extraActive=-1; extraRevision++;
    remember_disk(NULL); forget_recovery();
    active=0; forms=first=1; settings=(Settings){0,1,L"",0,0,0,1,0,0,kind}; wcscpy_s(settings.name,49,name);
    free(doc.controls);
    doc=(Design){.width=480,.height=320,.sel=-1,.title=L"Main"};
    if(kind) wcscpy_s(doc.title,64,name);
    *path=0;
    set_source_text(0,kind?projectKinds[kind].code:starter());
    set_source_text(1,kind?projectKinds[kind].header:L"typedef struct {\r\n    unsigned count;\r\n} MainState;\r\n");
    reset_view(); return 1;
}
void new_click(Main *m) { (void)m; new_project(KIND_WINDOW,projectKinds[0].start); }
