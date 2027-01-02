/* Exercise project files, editing and the application features they enable. */
static const unsigned char redPixel[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,2,0,0,0,144,119,83,222,0,0,0,12,73,68,65,84,120,156,99,120,160,32,0,0,2,244,1,17,196,195,112,12,0,0,0,0,73,69,78,68,174,66,96,130};
static int build_fixture(int kind) {
    start_build(kind);
    if(!job || WaitForSingleObject(job,120000)!=WAIT_OBJECT_0) return 0;
    poll_build(); return 1;
}
static void type_text(PCWSTR text) { SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)text); }
static int editing_test(void) {
    dirty=0; new_click(app);
    if(usable_id(L"far") || usable_id(L"interface") || !usable_id(L"farm")) return 1;
    /* Undo history and the caret survive visits to the designer and header. */
    set_source_text(0,L"int first;\r\nint second;\r\n");
    switch_view(1); SendMessageW(app->source,EM_SETSEL,4,9); type_text(L"third");
    switch_view(0); switch_view(2); switch_view(0); switch_view(1);
    if(caret()!=9 || !SendMessageW(app->source,EM_CANUNDO,0,0)) return 2;
    SendMessageW(app->source,EM_UNDO,0,0); capture_source();
    if(wcscmp(source[0],L"int first;\r\nint second;\r\n")) return 3;
    /* New lines follow the block structure. One undo removes the edit. */
    SendMessageW(app->source,EM_SETSEL,0,-1); type_text(L"    if(1) {");
    new_line(); type_text(L"x();"); new_line();
    if(!close_block()) return 4;
    capture_source();
    if(wcscmp(source[0],L"    if(1) {\r\n        x();\r\n    }")) return 5;
    SendMessageW(app->source,EM_SETSEL,0,-1); indent_lines(0); capture_source();
    if(wcsncmp(source[0],L"        if(1) {\r\n            x();",28)) return 6;
    SendMessageW(app->source,EM_SETSEL,0,-1); indent_lines(1); capture_source();
    if(wcscmp(source[0],L"    if(1) {\r\n        x();\r\n    }")) return 7;
    goto_line(2); if(caret()!=12) return 8;
    SendMessageW(app->source,EM_SETSEL,0,-1); type_text(L"cat Cat concat");
    quick_replace(); SetWindowTextW(findBox,L"cat"); SetWindowTextW(replaceBox,L"cats");
    replace_all(); capture_source();
    if(wcscmp(source[0],L"cats cats concats")) return 9;
    SendMessageW(app->source,EM_UNDO,0,0); capture_source();
    if(wcscmp(source[0],L"cat Cat concat")) return 10;
    SendMessageW(app->source,EM_SETSEL,0,0); replace_next(); replace_next(); capture_source();
    if(wcscmp(source[0],L"cats Cat concat")) return 11;
    close_find();
    /* Groups move, align and disappear together. */
    dirty=0; new_click(app);
    add(0,24,24,NULL); add(0,200,80,NULL); add(0,96,160,NULL);
    command(SELECTALL); if(picks()!=3) return 12;
    lead_item(0); command(ALIGNLEFT);
    if(doc.controls[1].x!=24 || doc.controls[2].x!=24) return 13;
    undo_click(app); if(doc.controls[1].x!=200) return 14;
    select_item(-1); command(SELECTALL); command(SPREADY);
    if(doc.controls[1].y-doc.controls[0].y-doc.controls[0].h!=doc.controls[2].y-doc.controls[1].y-doc.controls[1].h) return 15;
    int before=nu; MSG key={0}; key.message=WM_KEYDOWN; key.wParam=VK_RIGHT; key.hwnd=canvas;
    SetFocus(canvas);
    int x=doc.controls[1].x;
    for(int i=0;i<5;i++) ide_key(&key);
    if(doc.controls[1].x<=x || nu!=before+1) return 16;
    command(DUP); if(doc.count!=6 || picks()!=3) return 17;
    DWORD confirm=options.confirmRemove; options.confirmRemove=0; erase(); options.confirmRemove=confirm;
    if(doc.count!=3) return 18;
    undo_click(app); if(doc.count!=6) return 19;
    return 0;
}
static int storage_test(wchar_t *base) {
    wchar_t file[MAX_PATH],which[MAX_PATH]; static wchar_t text[CAP];
    dirty=0; new_click(app);
    add(1,16,16,NULL); add(2,16,60,NULL); add(0,16,110,NULL); add(9,200,16,NULL); add(1,16,160,NULL); add(6,200,136,NULL); wcscpy(current()->text,L"");
    doc.controls[2].style=S_BOLD; wcscpy(doc.controls[2].anchor,L"r"); doc.controls[2].x=doc.width-112; doc.controls[2].y=272; doc.controls[2].w=96;
    doc.controls[1].tab=2; wcscpy(doc.controls[1].leave,L"name_leave");
    doc.controls[4].style=S_HIDDEN; doc.controls[4].color=0x112234; doc.controls[4].font=24; doc.controls[4].align=3;
    wcscpy(doc.controls[3].text,L"red.png");
    wcscpy(doc.controls[2].text,L"what??!"); /* A trigraph before C23. */
    wcscpy(doc.load,L"form_load"); wcscpy(doc.close,L"form_close"); wcscpy(doc.resize,L"form_resize");
    wcscpy(doc.controls[2].event,L"go_click");
    wchar_t menu[]=L"&File\r\n\r\n  &Add [Ctrl+Shift+A] > add_click\r\n  -\r\n  &Crash > crash_click\r\n";
    if(check_menu(menu,doc.menu)) return 30;
    wchar_t bad[]=L"&File\r\n  Broken [Zap] > x\r\n"; if(check_menu(bad,text)!=2) return 31;
    set_source_text(0,L"#include \"Main.ui.h\"\r\n#include \"helper.h\"\r\n#include <windows.h>\r\n"
        L"void form_load(Main *f) { wchar_t d[300]; GetCurrentDirectoryW(300,d); ui_text(f->text1,d); ui_set_int(f->label1,twice(21)); }\r\n"
        L"void form_close(Main *f) { if(ui_count(f->list1)==2) { ui_clear(f->list1); ui_cancel(); } }\r\n"
        L"void form_resize(Main *f) { f->state.count++; }\r\nvoid name_leave(Main *f) { ui_visible(f->label2,1); }\r\n"
        L"void go_click(Main *f) { int v=0; ui_text(f->label1,ui_get_int(f->label1,&v)?L\"42\":L\"bad\"); ui_enable(f->button1,0); }\r\n"
        L"void add_click(Main *f) { ui_add(f->list1,L\"one\"); ui_add(f->list1,L\"two\"); ui_select(f->list1,1); }\r\n"
        L"void crash_click(Main *f) { volatile int *p=0; *p=f->state.count; }\r\n");
    if(!add_extra(L"helper.c") || view!=3) return 32;
    SendMessageW(app->source,EM_SETSEL,0,-1); type_text(L"#include \"ui.h\"\r#include \"helper.h\"\rint twice(int n) { return 2*n; }\r");
    if(!add_extra(L"helper.h")) return 33;
    SendMessageW(app->source,EM_SETSEL,0,-1); type_text(L"#pragma once\rint twice(int);\r");
    open_extra(0); capture_source(); if(!wcsstr(source[2],L"2*n")) return 34;
    if(add_extra(L"..\\x.c") || add_extra(L"ui.h") || extraCount!=2) return 35;
    swprintf_s(base,MAX_PATH,L"%s\\store",jobdir); CreateDirectoryW(jobdir,NULL); CreateDirectoryW(base,NULL);
    GetFullPathNameW(base,MAX_PATH,path,NULL); wcscat(path,L"\\Store.visualc"); wcscpy(base,path);
    if(!extra_path(file,base,L"red.png")) return 36;
    FILE *png=_wfopen(file,L"wb"); if(!png) return 36;
    fwrite(redPixel,1,sizeof redPixel,png); fclose(png);
    set_view(0); add_form(); goto_page(0,0);
    if(!save_project(0)) return 37;
    static Design copy; wchar_t *saved=_wcsdup(serialize_page(&pages[0].layout)); if(!saved) return 38;
    dirty=0; load_project(base);
    if(wcscmp(saved,serialize_page(&pages[0].layout)) || doc.controls[2].style!=S_BOLD || wcscmp(doc.close,L"form_close") || extraCount!=2 || !wcsstr(extras[0].text,L"2*n") || dirty) return 39;
    free(saved);
    /* One locked file must leave every other file as it was. */
    wchar_t code[MAX_PATH]; file_for(code,base,0,1);
    int left=doc.controls[0].x; doc.controls[0].x+=8; add_source(0,L"/* edit */\r\n"); changed();
    HANDLE lock=CreateFileW(code,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(!store_page() || write_project(base)) return 40;
    CloseHandle(lock);
    if(!file_for(file,base,0,0) || !read_file(file,text) || wcschr(text,'%') || !parse(text,&copy) || copy.controls[0].x!=left) return 41;
    swprintf_s(file,MAX_PATH,L"%s.tmp%lu",base,GetCurrentProcessId()); if(GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES) return 42;
    /* A second program's edit is noticed. Our own save is not. */
    if(disk_changed(which) || !save_project(0) || disk_changed(which)) return 43;
    Sleep(30); if(!read_file(code,text)) return 44;
    wcscat(text,L"/* other */\r\n"); write_file(code,text);
    if(!disk_changed(which) || _wcsicmp(which,code)) return 45;
    dirty=0; load_project(base);
    /* The recovery copy restores unsaved text and still names the project. */
    add_source(0,L"/* unsaved */\r\n"); editorStale[0]=1; dirty=1;
    if(!save_recovery()) return 46;
    wchar_t dir[64],kept[64]; wcscpy(dir,recoveryDir); swprintf_s(kept,64,L"%s-test",dir); *recoveryDir=0;
    remove_tree(kept); if(!MoveFileW(dir,kept)) return 47;
    load_project(base); if(wcsstr(source[0],L"unsaved")) return 48;
    int ok=recover_from(kept); remove_tree(kept);
    if(!ok || !dirty || _wcsicmp(path,base) || !wcsstr(source[0],L"unsaved") || forms!=2 || extraCount!=2) return 49;
    dirty=0; load_project(base);
    if(folder_owner(L"work12",L"work")!=12 || folder_owner(L"work12x",L"work") || folder_owner(L"worker",L"work")) return 50;
    return 0;
}
/* The project file by itself: names of its own, mistakes, removed forms and
   projects of version 0.2.0. Ends with the project of the caller open. */
static int project_file_test(PCWSTR kept) {
    static wchar_t text[CAP],old[CAP]; wchar_t dir[MAX_PATH],base[MAX_PATH],file[MAX_PATH]; static ProjectFile p;
    static const struct { PCWSTR text; int line; } bad[]={{L"name = A\r\nform = A.form\r\ncolour = red\r\n",3},{L"form = ..\\A.form",1},{L"form = A.form\nform = a.form",2},
        {L"theme = pink",1},{L"version = 1.0",1},{L"source = ui.h",1},{L"form",1},{L"# nothing\r\nname = A",0},{L"form = A.form\nstart = B.form",0},{L"type = console\ncode = A.c",0},{L"name = two words",1}};
    for(size_t i=0;i<_countof(bad);i++) {
        wcscpy(text,bad[i].text); int ok=read_project(text,&p); free(p.forms); p.forms=NULL;
        if(ok || p.line!=bad[i].line) { wprintf(L"Case %d: %d, line %d\n",(int)i,ok,p.line); return 51; }
    }
    wcscpy(text,L"  # comment\n\n FORM=x\n"); if(read_project(text,&p) || p.line!=3) return 51;
    swprintf_s(dir,MAX_PATH,L"%s\\named",jobdir); CreateDirectoryW(dir,NULL); GetFullPathNameW(dir,MAX_PATH,base,NULL); wcscat(base,L"\\My game.visualc");
    dirty=0; new_click(app); add(0,16,16,NULL); add_form(); add_form(); first=2; wcscpy(path,base);
    if(!save_project(0) || !file_for(file,base,2,0) || wcscmp(leaf_of(file),L"My game.Form3.form") || GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) return 52;
    /* Form 2 gets another name, as someone might do by hand. */
    for(int i=0;i<3;i++) { wchar_t to[MAX_PATH]; if(!file_for(file,base,1,i) || !part_path(to,base,L"Scores",0,i) || !MoveFileExW(file,to,MOVEFILE_REPLACE_EXISTING)) return 53; }
    if(!read_file(base,text)) return 53;
    for(wchar_t *at;(at=wcsstr(text,L"My game.Form2.form"))!=NULL;) { memmove(at+11,at+18,(wcslen(at+18)+1)*sizeof *at); wmemcpy(at,L"Scores.form",11); }
    if(!write_file(base,text)) return 53;
    dirty=0; load_project(base);
    if(_wcsicmp(path,base) || forms!=3 || first!=2 || wcscmp(pages[1].file,L"Scores") || *pages[0].file || *pages[2].file) return 54;
    wcscpy(old,project_source(base)); if(wcscmp(old,text)) return 54;
    /* The third form moves up to the second place and its old files go. */
    if(!store_page()) return 55;
    free_page(pages+1); pages[1]=pages[2]; forms=2; first=1; active=0; dirty=1; load_page(0,0);
    if(!save_project(0)) return 55;
    if(!part_path(file,base,L"Scores",0,0) || GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES || !part_path(file,base,L"My game.Form3",0,1) || GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES ||
        !part_path(file,base,L"My game.Form2",0,1) || GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) return 56;
    /* A program without windows saves its two files under plain names. */
    GetFullPathNameW(dir,MAX_PATH,base,NULL); wcscat(base,L"\\Tool.visualc"); dirty=0; new_project(KIND_CONSOLE,L"Tool"); wcscpy(path,base);
    if(!save_project(0) || !file_for(file,base,0,2) || wcscmp(leaf_of(file),L"Tool.h") || GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES ||
        !part_path(file,base,L"Tool",0,0) || GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES) return 57;
    /* Version 0.2.0 had only forms. Saving adds the project file. */
    GetFullPathNameW(dir,MAX_PATH,base,NULL); wcscat(base,L"\\Old.form"); wcscpy(file,base); dirty=0;
    write_file(file,L"Old one|1 400 300 50 50 1 1 1 0 Oldie 2 0 1 3 2 1\r\n% more.c\r\nButton go 16 16 96 32 - - Go\r\n");
    extra_path(file,base,L"Old.c"); write_file(file,L"int a;\r\n"); extra_path(file,base,L"Old.state.h"); write_file(file,L"typedef struct { int b; } MainState;\r\n"); extra_path(file,base,L"more.c"); write_file(file,L"int c;\r\n");
    load_project(base);
    if(wcscmp(leaf_of(path),L"Old.visualc") || !dirty || doc.count!=1 || extraCount!=1 || settings.optimize!=1 || settings.strict || settings.theme!=2 || settings.major!=3 || wcscmp(settings.name,L"Oldie")) return 58;
    imported=0; if(!save_project(0)) return 58; /* Without a change to the recent projects. */
    dirty=0; load_project(base); if(dirty || doc.count!=1 || extraCount!=1 || settings.major!=3) return 59;
    dirty=0; load_project(kept); return _wcsicmp(path,kept)?59:0;
}
static int shown_pixel(HWND item,COLORREF want) {
    /* The form paints pictures for the control, so capture all of it. */
    HWND w=GetParent(item); RECT r,at; GetClientRect(w,&r); GetWindowRect(item,&at); MapWindowPoints(NULL,w,(POINT *)&at,2);
    HDC screen=GetDC(NULL),dc=CreateCompatibleDC(screen); HBITMAP map=CreateCompatibleBitmap(screen,r.right,r.bottom);
    HGDIOBJ old=SelectObject(dc,map);
    PrintWindow(w,dc,PW_CLIENTONLY|2);
    COLORREF got=GetPixel(dc,(at.left+at.right)/2,(at.top+at.bottom)/2);
    DeleteObject(SelectObject(dc,old)); DeleteDC(dc); ReleaseDC(NULL,screen);
    return got==want;
}
static int application_test(PCWSTR base) {
    wchar_t text[300],folder[MAX_PATH],log[180]; int ok=1;
    if(_wgetenv(L"VISUALC_DOCS")) {
        SetWindowPos(frame,NULL,20,20,dip(1360),dip(900),SWP_NOZORDER);
        command(SELECTALL); lead_item(1); preview(frame,L"build\\group.bgra");
        open_extra(0); quick_replace(); SetWindowTextW(findBox,L"twice"); preview(frame,L"build\\files.bgra");
        close_find(); set_view(0); select_item(-1);
    }
    ULONGLONG start=GetTickCount64();
    if(!build_fixture(0) || !child) return 60;
    ULONGLONG cold=GetTickCount64()-start;
    WaitForInputIdle(child,10000); testWindow=NULL; EnumWindows(find_app,GetProcessId(child));
    if(!testWindow) return 61;
#define CHECK(code,test) if(ok==1 && !(test)) ok=code
    project_folder(folder);
    CHECK(62,fixture_text(101,folder)); CHECK(63,fixture_text(100,L"42")); CHECK(64,fixture_text(102,L"what??!"));
    CHECK(65,!(GetWindowLongPtrW(GetDlgItem(testWindow,104),GWL_STYLE)&WS_VISIBLE));
    /* The first frame can take a moment to reach the compositor. */
    int shown=0;
    for(int i=0;i<40 && !shown;i++) { Sleep(50); shown=shown_pixel(GetDlgItem(testWindow,103),RGB(0xE0,0x20,0x10)); }
    CHECK(66,shown);
    CHECK(67,GetMenuItemCount(GetMenu(testWindow))==1);
    RECT a,b,f; GetWindowRect(testWindow,&f); GetWindowRect(GetDlgItem(testWindow,102),&a);
    SetWindowPos(testWindow,NULL,0,0,f.right-f.left+120,f.bottom-f.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    GetWindowRect(GetDlgItem(testWindow,102),&b);
    CHECK(68,b.left==a.left+120 && b.right-b.left==a.right-a.left);
    SendMessageW(GetDlgItem(testWindow,102),BM_CLICK,0,0);
    CHECK(69,fixture_text(100,L"42") && !IsWindowEnabled(GetDlgItem(testWindow,102)));
    HMENU drop=GetSubMenu(GetMenu(testWindow),0);
    SendMessageW(testWindow,WM_COMMAND,GetMenuItemID(drop,0),0);
    HWND list=GetDlgItem(testWindow,105);
    CHECK(70,SendMessageW(list,LB_GETCOUNT,0,0)==2 && SendMessageW(list,LB_GETCURSEL,0,0)==1);
    SendMessageW(testWindow,WM_CLOSE,0,0);
    CHECK(71,IsWindow(testWindow) && !SendMessageW(list,LB_GETCOUNT,0,0));
    end_fixture(); CHECK(72,WaitForSingleObject(child,0)==WAIT_OBJECT_0);
    if(ok!=1) return ok;
    /* Only the edited unit compiles again. */
    add_source(0,L"/* touch */\r\n"); editorStale[0]=1; dirty=1;
    start=GetTickCount64(); if(!build_fixture(0) || !child) return 73;
    swprintf_s(text,300,L"First build and launch: %llu ms\r\nOne edited form: %llu ms",cold,GetTickCount64()-start);
    swprintf_s(log,180,L"%s\\cache.txt",jobdir); write_file(log,text);
    WaitForInputIdle(child,10000); testWindow=NULL; EnumWindows(find_app,GetProcessId(child));
    if(!testWindow) return 73;
    end_fixture();
    /* A compiler error names the additional file. */
    open_extra(0); add_source(2,L"int broken(void) { return nothing; }\r\n"); editorStale[2]=1; sync_editor(2); capture_source();
    if(!build_fixture(0)) return 74;
    static wchar_t report[CAP]; GetWindowTextW(output,report,CAP);
    if(!wcsstr(report,L"helper.c") || !wcsstr(report,L"nothing")) return 75;
    dirty=0; load_project(base);
    /* Cancel leaves the IDE ready for another build. */
    add_source(0,L"/* cancel */\r\n"); editorStale[0]=1;
    start_build(0); if(!job) return 76;
    command(STOP); if(WaitForSingleObject(job,20000)!=WAIT_OBJECT_0) return 77;
    poll_build(); if(job || canceling) return 78;
    /* The debugger starts in the same folder. It moves a breakpoint to code
       and explains a crash inside an event handler. */
    load_project(base); set_view(1);
    wchar_t *at=wcsstr(source[0],L"/* other */"); if(!at) return 79;
    int row=1; for(wchar_t *p=source[0];p<at;p++) row+=*p=='\n';
    nbreak=2; breaks[0]=(StopPoint){0,1}; breaks[1]=(StopPoint){0,row};
    debug_action(DBG_RESUME);
    if(!job || WaitForSingleObject(job,120000)!=WAIT_OBJECT_0) return 80;
    poll_build(); if(!debugging()) return 81;
    int step=wait_debug(20000);
    if(step==DBG_LINES) step=wait_debug(20000);
    if(step!=1 || session.line!=4 || nbreak!=1 || breaks[0].line!=4) ok=82;
    if(ok==82) {
        GetWindowTextW(output,report,CAP); swprintf_s(log,180,L"%s\\stop.txt",jobdir);
        swprintf_s(text,300,L"step %d, line %d, %d breakpoints, first %d, last %d of %d\r\n",step,session.line,nbreak,breaks[0].line,breaks[1].line,row);
        write_file(log,wcscat(text,L"")); wcscat_s(text,300,L""); swprintf_s(log,180,L"%s\\trace.txt",jobdir); write_file(log,report);
    }
    if(ok==1) {
        debug_action(DBG_RESUME);
        for(int i=0;i<100 && !(testWindow=FindWindowW(L"VisualCForm1",doc.title));i++) Sleep(50);
        drop=testWindow?GetSubMenu(GetMenu(testWindow),0):NULL;
        if(!drop) ok=83;
        else {
            PostMessageW(testWindow,WM_COMMAND,GetMenuItemID(drop,2),0);
            if(wait_debug(20000)!=1 || !session.crashed || session.line!=10) ok=84;
            GetWindowTextW(output,report,CAP);
            if(ok==1 && (!wcsstr(report,L"Access violation (0xC0000005)") || !wcsstr(report,L"writing address"))) ok=85;
        }
    }
    if(debugging()) { debug_action(DBG_END); wait_debug(5000); }
    nbreak=0; describe_exit(text,300,0xC0000005);
    if(ok==1 && !wcsstr(text,L"Access violation")) ok=86;
#undef CHECK
    return ok==1?0:ok;
}
static HWND open_dialog(int id,DLGPROC proc) {
    HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(id),frame,proc);
    if(w && _wgetenv(L"VISUALC_DOCS")) {
        wchar_t file[40]; swprintf_s(file,40,L"build\\dialog%d.bgra",id);
        ShowWindow(w,SW_SHOWNOACTIVATE); preview(w,file);
    }
    return w;
}
static int dialog_test(void) {
    dirty=0; new_click(app);
    add(0,24,24,NULL); add(0,24,80,NULL); command(SELECTALL);
    HWND w=open_dialog(106,control_dialog); if(!w) return 90;
    SetDlgItemTextW(w,606,L"20"); SetDlgItemTextW(w,607,L"#102030"); CheckDlgButton(w,604,BST_CHECKED); CheckDlgButton(w,601,BST_UNCHECKED);
    SendMessageW(w,WM_COMMAND,IDOK,0); DestroyWindow(w);
    for(int i=0;i<2;i++) if(doc.controls[i].font!=20 || doc.controls[i].color!=0x102031 || doc.controls[i].style!=(S_BOLD|S_DISABLED)) return 91;
    undo_click(app); if(doc.controls[0].font || doc.controls[1].color) return 92;
    select_item(0); w=open_dialog(106,control_dialog); if(!w) return 90;
    SetDlgItemTextW(w,612,L"again"); SendMessageW(w,WM_COMMAND,IDOK,0); DestroyWindow(w);
    if(wcscmp(doc.controls[0].twice,L"again") || !handler_body(L"again")) return 93;
    w=open_dialog(107,form_dialog); if(!w) return 90;
    CheckDlgButton(w,621,BST_CHECKED); SetDlgItemTextW(w,625,L"pressed"); SendMessageW(w,WM_COMMAND,IDOK,0); DestroyWindow(w);
    if(!doc.fixed || wcscmp(doc.key,L"pressed") || !handler_body(L"pressed")) return 94;
    w=open_dialog(108,menus_dialog); if(!w) return 90;
    SendMessageW(w,WM_COMMAND,IDOK,0); DestroyWindow(w);
    if(!wcsstr(doc.menu,L"open_click") || !handler_body(L"exit_click")) return 95;
    switch_view(1);
    w=open_dialog(109,goto_dialog); if(!w) return 90;
    DestroyWindow(w); switch_view(0);
    w=open_dialog(110,file_dialog); if(!w) return 90;
    DestroyWindow(w);
    select_item(-1); open_event();
    if(!view || wcscmp(doc.load,L"form_load") || !handler_body(L"form_load")) return 96;
    /* Everything those dialogs wrote has to compile. */
    int ok=build_fixture(0) && child;
    if(!ok) return 97;
    WaitForInputIdle(child,10000); testWindow=NULL; EnumWindows(find_app,GetProcessId(child));
    if(!testWindow || GetWindowLongPtrW(testWindow,GWL_STYLE)&WS_MAXIMIZEBOX) return 98;
    end_fixture(); return 0;
}
#include "property_test.inc"
int project_test(void) {
    wchar_t base[MAX_PATH];
    int result=editing_test();
    if(!result) result=storage_test(base);
    if(!result) result=project_file_test(base);
    if(!result) result=application_test(base);
    if(!result) result=dialog_test();
    if(!result) result=property_test();
    if(result) wprintf(L"Project test stopped at %d.\n",result);
    nbreak=0; dirty=0;
    return result;
}
