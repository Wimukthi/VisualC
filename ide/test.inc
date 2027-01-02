/* Exercise native input, generation and the separately compiled application's window. */
static void mouse(UINT msg,int x,int y) {
    SendMessageW(canvas,msg,0,MAKELPARAM(dip(x),dip(y)));
}
static HWND testWindow;
static int load_source(PCWSTR name) { wchar_t *t=read_text(name); if(!t) return 0; keep_source(0,t); return 1; }
static BOOL CALLBACK find_app(HWND w,LPARAM id) {
    DWORD pid;
    GetWindowThreadProcessId(w,&pid);
    if (pid==(DWORD)id && GetDlgItem(w,100)) { testWindow=w; return FALSE; }
    return TRUE;
}
int designer_test(void) {
    new_click(app);
    if (!canvas || !prop[0] || doc.count) return 20;
    for (int i=0;i<PANELS;i++) {
        dock_panel(i,1);
        if (GetWindowLongPtrW(pane[i],GWL_STYLE)&WS_CHILD) return 40+i;
        dock_panel(i,0);
        if (GetParent(pane[i])!=frame) return 44+i;
        command(i<FIRST_PANE?PANE0+i:EXT_BASE+(int)(extraPane[i-FIRST_PANE]-builtExtensions));
        if (!hidden[i]) return 48+i;
    }
    command(RESET);
    for(int j=0;j<customBarCount;j++) for(const Action *a=extraBar[j]->actions;a->id;a++) if(a->id>0 && !lookup(a->id)) return 52;
    SendMessageW(pane[PROJECT],WM_LBUTTONDOWN,0,MAKELPARAM(dip(55),dip(90)));
    if (view!=1) return 53;
    command(DESIGN);
    SendMessageW(pane[LAYOUT],WM_LBUTTONDOWN,0,MAKELPARAM(dip(142),dip(60)));
    SendMessageW(pane[LAYOUT],WM_LBUTTONUP,0,MAKELPARAM(dip(142),dip(60)));
    if (!doc.startX || !doc.startY) return 54;
    POINT drop={dip(ox+z(40)),dip(oy+z(40))};
    MapWindowPoints(canvas,pane[TOOLS],&drop,1);
    SendMessageW(pane[TOOLS],WM_LBUTTONDOWN,0,MAKELPARAM(dip(50),dip(70)));
    SendMessageW(pane[TOOLS],WM_LBUTTONUP,0,MAKELPARAM(drop.x,drop.y));
    if (doc.count!=1 || current()->x!=40) return 21;
    mouse(WM_LBUTTONDOWN,ox+48,oy+48);
    mouse(WM_MOUSEMOVE,ox+64,oy+64);
    mouse(WM_LBUTTONUP,ox+64,oy+64);
    if (current()->x!=56) return 22;
    mouse(WM_LBUTTONDOWN,ox+171,oy+95);
    mouse(WM_MOUSEMOVE,ox+187,oy+107);
    mouse(WM_LBUTTONUP,ox+187,oy+107);
    if (current()->w!=128) return 23;
    undo_click(app); if (current()->w!=112) return 24;
    redo_click(app); if (current()->w!=128) return 25;
    SetWindowTextW(prop[0],L"greet"); SendMessageW(prop[0],EM_SETMODIFY,TRUE,0); commit(0);
    if (wcscmp(current()->name,L"greet")) return 26;
    add(1,16,120,NULL);
    for (int k=2;k<NT;k++) add(k,240,16+k*32,NULL);
    mouse(WM_LBUTTONDBLCLK,ox+64,oy+64);
    if (!view || !wcsstr(source[0],L"void greet_click")) return 27;
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L"ui_text(form->label1, L\"Worked\");");
    switch_view(0);
    size_t length=wcslen(source[0]);
    open_event();
    if (wcslen(source[0])!=length) return 28;
    switch_view(0);
    CreateDirectoryW(jobdir,NULL);
    GetFullPathNameW(jobdir,MAX_PATH,path,NULL); wcscat(path,L"\\Roundtrip.visualc");
    wcscpy(doc.title,L"Designer test");
    /* Exercise growth, history ownership and a real compiled HWND past 128. */
    while(doc.count<160) {
        int previous=doc.count;
        add(1,20,220,&doc.controls[1]);
        if(doc.count!=previous+1) return 260;
    }
    undo_click(app); if(doc.count!=159) return 261;
    redo_click(app); if(doc.count!=160) return 262;
    if (!save_project(0)) return 29;
    static wchar_t text[CAP]; static Design reload;
    wchar_t saved[MAX_PATH]; if (!file_for(saved,path,0,0) || !read_file(saved,text) || !parse(text,&reload) || reload.startX!=doc.startX || reload.startY!=doc.startY || reload.count!=160 ||
        wcscmp(reload.controls[0].event,L"greet_click") || wcscmp(reload.title,doc.title)) return 30;
    settings.optimize=1; settings.strict=0;
    ULONGLONG start=GetTickCount64();
    start_build(0);
    if (!job || WaitForSingleObject(job,30000)!=WAIT_OBJECT_0) return 31;
    poll_build();
    if (!child) return 32;
    wchar_t rspPath[180];
    swprintf_s(rspPath,180,L"%s\\units.rsp",jobdir);
    if(!read_file(rspPath,text) || (!wcsstr(text,L"/O1") && !wcsstr(text,L"-Os")) || wcsstr(text,L"/WX") || wcsstr(text,L"-Werror")) return 213;
    wchar_t benchmark[128],logPath[180];
    swprintf_s(benchmark,128,L"Size-optimized build and launch: %llu ms",GetTickCount64()-start);
    swprintf_s(logPath,180,L"%s\\timing.txt",jobdir); write_file(logPath,benchmark);
    WaitForInputIdle(child,5000);
    EnumWindows(find_app,GetProcessId(child));
    if (!testWindow || !GetDlgItem(testWindow,259)) return 33;
    SendMessageW(GetDlgItem(testWindow,100),BM_CLICK,0,0);
    SendMessageW(GetDlgItem(testWindow,101),WM_GETTEXT,128,(LPARAM)text);
    PostMessageW(testWindow,WM_CLOSE,0,0);
    if (wcscmp(text,L"Worked")) return 34;
    if (WaitForSingleObject(child,5000)!=WAIT_OBJECT_0) return 35;
    start=GetTickCount64(); start_build(0);
    if (!job || WaitForSingleObject(job,30000)!=WAIT_OBJECT_0) return 36;
    poll_build();
    if (!identical || !child) return 37;
    swprintf_s(benchmark+wcslen(benchmark),64,L"\r\nRepeat launch: %llu ms",GetTickCount64()-start);
    write_file(logPath,benchmark);
    WaitForInputIdle(child,5000);
    EnumWindows(stop_window,GetProcessId(child));
    /* Force a layout larger than the separate source editor limit, then
       round-trip it as the startup page of a project beyond twelve forms. */
    for(int n=2;n<=15;n++) { add_form(); if(forms!=n) return 271; }
    first=15;
    add(1,10,10,NULL);
    if(!reserve_controls(&doc,1400)) return 272;
    for(int i=1;i<1400;i++) {
        Widget *w=doc.controls+i;
        *w=doc.controls[0];
        swprintf_s(w->name,64,L"stress%d",i);
        for(int k=0;k<210;k++) w->text[k]='x';
        w->text[210]=0;
    }
    doc.count=1400;
    if(!save_project(0)) return 273;
    wchar_t project[MAX_PATH]; wcscpy(project,path);
    new_click(app);
    load_project(project);
    if(forms!=15 || active!=14 || doc.count!=1400 || wcscmp(doc.controls[1399].name,L"stress1399")) return 274;
    goto_page(0,0);
    if(doc.count!=160 || !wcsstr(source[0],L"greet_click")) return 275;
    return 0;
}
static int wait_debug(int timeout) {
    ULONGLONG end=GetTickCount64()+timeout;
    while (GetTickCount64()<end) {
        MSG m;
        if (PeekMessageW(&m,frame,DBG_NOTIFY,DBG_NOTIFY,PM_REMOVE)) {
            DispatchMessageW(&m);
            return (int)m.wParam;
        }
        Sleep(15);
    }
    return -1;
}
int advanced_test(void) {
    new_click(app);
    add(13,32,32,NULL);
    wcscpy(current()->text,L"300"); wcscpy(current()->event,L"tick");
    set_source_text(0,L"#include \"Main.ui.h\"\r\nvoid tick(Main *form) {\r\n    unsigned value = form->state.count;\r\n    form->state.count = value + 1;\r\n    if (value == 0) ui_show(2);\r\n}\r\n");
    add_form();
    add(0,40,40,NULL); wcscpy(current()->event,L"tick");
    set_source_text(0,L"#include \"Main.ui.h\"\r\nvoid tick(Main *form) { (void)form; ui_close(2); }\r\n");
    goto_page(0,1);
    CreateDirectoryW(jobdir,NULL);
    wchar_t base[MAX_PATH]; GetFullPathNameW(jobdir,MAX_PATH,base,NULL);
    wcscat(base,L"\\Example.visualc"); wcscpy(path,base);
    settings=(Settings){1,1,L"TwoForms",2,1,1,2,3,4};
    if (!save_project(0)) return 60;
    new_click(app); load_project(base);
    if (settings.optimize!=1 || settings.theme!=2 || settings.warn!=1 || !settings.symbols || settings.major!=2 || settings.minor!=3 || settings.patch!=4 || wcscmp(settings.name,L"TwoForms") || forms!=2 || wcscmp(pages[1].layout.controls[0].event,L"tick")) return 61;
    switch_view(1);
    int at=(int)SendMessageW(app->source,EM_LINEINDEX,3,0);
    SendMessageW(app->source,EM_SETSEL,at+10,at+10);
    complete(1);
    if (SendMessageW(completion,LB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)L"timer1")==LB_ERR) return 70;
    ShowWindow(completion,SW_HIDE);
    SendMessageW(app->source,EM_SETSEL,at+16,at+16);
    complete(1);
    if (SendMessageW(completion,LB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)L"count")==LB_ERR) return 71;
    ShowWindow(completion,SW_HIDE);
    int line2=(int)SendMessageW(app->source,EM_LINEINDEX,1,0);
    if (color_at(shown_code(),line2)!=code[CODE_KEYWORD]) return 72;
    SendMessageW(app->source,EM_SETSEL,at,at);
    toggle_breakpoint();
    if (!nbreak || breaks[0].line!=4) return 62;
    debug_action(DBG_RESUME);
    if (!job || WaitForSingleObject(job,60000)!=WAIT_OBJECT_0) return 63;
    poll_build();
    if (!debugging()) return 64;
    int step=wait_debug(20000);
    static wchar_t trace[20000]; GetWindowTextW(output,trace,20000);
    wchar_t dest[220]; swprintf_s(dest,220,L"%s\\debug.txt",jobdir); write_file(dest,trace);
    int result=0;
    if (step!=1 || session.line!=4 || session.page!=0) result=65;
    if (!result && !wcsstr(trace,L"value = 0")) result=69;
    if (!result) {
        debug_action(DBG_STEP);
        if (wait_debug(5000)!=1 || session.line!=5) result=66;
    }
    if (!result) {
        debug_action(DBG_RESUME);
        if (wait_debug(5000)!=1 || session.line!=4) result=67;
        if (!FindWindowW(L"VisualCForm2",L"Form2")) result=68;
    }
    if (debugging()) { debug_action(DBG_END); wait_debug(5000); }
    if (result) return result;
    GetFullPathNameW(L"Examples\\Clock.visualc",MAX_PATH,base,NULL);
    load_project(base);
    if (forms!=2 || wcscmp(doc.title,L"Session clock")) return 73;
    start_build(0);
    if (!job || WaitForSingleObject(job,60000)!=WAIT_OBJECT_0) return 74;
    poll_build();
    if (!child) { static wchar_t log[6000]; GetWindowTextW(output,log,6000); _putws(log); return 75; }
    WaitForInputIdle(child,5000);
    testWindow=NULL; EnumWindows(find_app,GetProcessId(child));
    if (!testWindow) return 76;
    SendMessageW(GetDlgItem(testWindow,102),BM_CLICK,0,0);
    HWND second=FindWindowW(L"VisualCForm2",L"Details");
    if (second) {
        HWND scroll=GetDlgItem(second,101);
        SendMessageW(second,WM_HSCROLL,SB_LINEDOWN,(LPARAM)scroll);
        SendMessageW(GetDlgItem(second,102),WM_GETTEXT,100,(LPARAM)trace);
    }
    PostMessageW(testWindow,WM_CLOSE,0,0);
    if (!second || wcscmp(trace,L"51")) return 77;
    return 0;
}
int semantic_test(void) {
    new_click(app);
    set_source_text(0,L"#include \"Main.ui.h\"\r\ntypedef struct { int rpm; double limit; } Motor;\r\nvoid test(Motor *m) { m->r; }\r\n");
    switch_view(1); editor_text();
    int pos=(int)(wcsstr(codeText,L"->r")-codeText)+3;
    Analysis *a=analysis_input(VC_COMPLETE,pos,pos-1);
    if (!a || !run_analysis(a)) return 81;
    int match=0;
    for(int i=0;i<a->result.count;i++) if (!wcscmp(a->result.choices[i],L"rpm")) match=1;
    free_analysis(a);
    if (!match) return 82;
    a=analysis_input(VC_CHECK,pos,pos);
    if (!run_analysis(a)) return 83;
    wchar_t file[220]; swprintf_s(file,220,L"%s\\diagnostics.txt",jobdir);
    write_file(file,a->result.message);
    if (!wcsstr(a->result.message,L"no member")) return 84;
    free_analysis(a);
    pos=(int)(wcsstr(codeText,L"Motor *")-codeText)+1;
    a=analysis_input(VC_DEFINITION,pos,pos);
    if (!run_analysis(a) || a->result.line!=2) { write_file(file,a->result.message); return 85; }
    free_analysis(a);
    fill_text(shown_code(),L"#include \"Main.ui.h\"\r#include <stdio.h>\r#include <windows.h>\rvoid call(Main *f){printf(\"%u\",f->state.count);}\r");
    a=analysis_input(VC_CHECK,0,0);
    if (!run_analysis(a) || !wcsstr(a->result.message,L"No semantic")) {
        write_file(file,a->result.message); return 92;
    }
    free_analysis(a);
    fill_text(shown_code(),L"int mul(int left,int right){return left*right;}\rint f(void){return mul(4,2);}\r");
    pos=(int)(wcsstr(codeText,L"mul(4,")-codeText)+6;
    a=analysis_input(VC_PARAMS,pos,pos);
    if(!a || !run_analysis(a) || !wcsstr(a->result.message,L"[ int right ]")) {
        if(a) write_file(file,a->result.message);
        return 105;
    }
    free_analysis(a);
    a=analysis_input(VC_REFS,pos-5,pos-5);
    if(!a || !run_analysis(a) || a->result.count<2 || !wcsstr(a->result.message,L"Form.c(2,")) {
        if(a) write_file(file,a->result.message);
        return 106;
    }
    free_analysis(a); unload_service(); return 0;
}
/* Fixtures run watched, so wrong uses of memory in VisualC itself show too. */
static int watchFixture=1;
static int launch_fixture(void) {
    debugBuild=watchFixture && can_watch()?2:0; start_build(0); if(!job) debugBuild=0;
    if (!job || WaitForSingleObject(job,60000)!=WAIT_OBJECT_0) return 0;
    poll_build();
    if (!child) return 0;
    WaitForInputIdle(child,10000); testWindow=NULL;
    EnumWindows(find_app,GetProcessId(child)); return testWindow!=NULL;
}
static int fixture_text(int id,PCWSTR expected) {
    wchar_t result[256]={0};
    SendMessageW(GetDlgItem(testWindow,id),WM_GETTEXT,256,(LPARAM)result);
    return !wcscmp(result,expected);
}
static void end_fixture(void) {
    PostMessageW(testWindow,WM_CLOSE,0,0); WaitForSingleObject(child,5000);
    wchar_t file[300]; static wchar_t log[CAP]; if(watch_report(file,0) && read_file(file,log)) { log[3000]=0; _putws(log); }
}
int integration_test(void) {
    wchar_t base[MAX_PATH]; GetFullPathNameW(L"Examples\\Contacts.visualc",MAX_PATH,base,NULL);
    load_project(base);
    if (wcscmp(doc.title,L"Contacts") || wcscmp(doc.controls[2].binding,L"people.name")) return 86;
    wchar_t folder[MAX_PATH]; GetFullPathNameW(jobdir,MAX_PATH,folder,NULL);
    swprintf_s(doc.controls[0].text,220,L"sqlite:+%s\\db%llu.db|contacts",folder,GetTickCount64());
    set_source_text(0,L"#include \"Main.ui.h\"\r\n"
        L"void add_click(Main *f){ui_db_new(f->people);}\r\n"
        L"void save_click(Main *f){ui_db_save(f->people);}\r\n"
        L"void cancel_click(Main *f){ui_db_move(f->people,0);}\r\n"
        L"void previous_click(Main *f){ui_db_delete(f->people);}\r\n");
    if (!launch_fixture()) return 87;
    SendMessageW(GetDlgItem(testWindow,102),WM_SETTEXT,0,(LPARAM)L"O'Brien");
    SendMessageW(GetDlgItem(testWindow,107),BM_CLICK,0,0);
    end_fixture();
    if (!launch_fixture()) return 88;
    int ok=fixture_text(102,L"O'Brien");
    SendMessageW(GetDlgItem(testWindow,102),WM_SETTEXT,0,(LPARAM)L"Updated");
    SendMessageW(GetDlgItem(testWindow,107),BM_CLICK,0,0);
    SendMessageW(GetDlgItem(testWindow,108),BM_CLICK,0,0);
    ok=ok && fixture_text(102,L"Updated");
    SendMessageW(GetDlgItem(testWindow,109),BM_CLICK,0,0);
    ok=ok && fixture_text(100,L"No records"); end_fixture();
    if (!ok) return 89;
    new_click(app); add(21,32,32,NULL); wcscpy(current()->text,L"Shell.Explorer.2");
    add(0,24,192,NULL); wcscpy(current()->event,L"check_click");
    add(1,180,192,NULL);
    set_source_text(0,L"#include \"Main.ui.h\"\r\nvoid check_click(Main *f) {\r\n"
        L"  wchar_t val[100];\r\n"
        L"  if(ui_ax_dispatch(f->activex1) && ui_ax_set(f->activex1,L\"Silent\",L\"True\") && "
        L"ui_ax_get(f->activex1,L\"Silent\",val,100)) ui_text(f->label1,L\"OK\");\r\n}\r\n");
    if (!launch_fixture()) return 90;
    SendMessageW(GetDlgItem(testWindow,101),BM_CLICK,0,0);
    ok=fixture_text(102,L"OK");
    wchar_t stat[220]={0},report[180]; SendMessageW(GetDlgItem(testWindow,100),WM_GETTEXT,220,(LPARAM)stat);
    swprintf_s(report,180,L"%s\\ax.txt",jobdir); write_file(report,stat);
    end_fixture(); return ok?0:91;
}
static int folding_test(void) {
    set_source_text(0,L"void foo(void) {\r\n  if(1){\r\n    puts(\"}\"); /* { */\r\n  }\r\n}\r\nvoid end(void) {}\r\n");
    switch_view(1);
    Code *c=shown_code(); if(opens_block(c,0)<0 || opens_block(c,1)<0 || opens_block(c,2)>=0 || opens_block(c,5)>=0) return 101;
    int end=(int)(wcsstr(codeText,L"void end")-codeText);
    POINT p={0},q={0};
    SendMessageW(app->source,EM_POSFROMCHAR,(WPARAM)&p,end);
    command(CONTRACT);
    SendMessageW(app->source,EM_POSFROMCHAR,(WPARAM)&q,end);
    if (c->foldCount!=1 || q.y>=p.y) return 102;
    wchar_t copy[256]; wcscpy(copy,source[0]); capture_source();
    if(wcscmp(source[0],copy)) return 103;
    if(SendMessageW(app->source,EM_EXLINEFROMCHAR,0,end)!=5) return 110;
    SendMessageW(app->source,EM_SETSEL,end,end);
    toggle_breakpoint();
    if(nbreak!=1 || breaks[0].line!=6) return 111;
    toggle_breakpoint();
    command(EXPAND);
    SendMessageW(app->source,EM_POSFROMCHAR,(WPARAM)&q,end);
    if(q.y!=p.y || dirty || c->foldCount) return 104;
    outline_action(0,begin_of(c,1)); if(c->foldCount!=1 || c->folds->line!=1 || c->folds->last!=3) return 112;
    /* Text above moves the closed block. Going inside opens it. */
    SendMessageW(app->source,EM_SETSEL,0,0); SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L"\r"); if(c->foldCount!=1 || c->folds->line!=2) return 118;
    SendMessageW(app->source,EM_UNDO,0,0); if(c->foldCount!=1 || c->folds->line!=1) return 119;
    int within=begin_of(c,2); SendMessageW(app->source,EM_SETSEL,within,within); if(c->foldCount) return 120;
    SendMessageW(app->source,EM_SETSEL,0,0);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L" ");
    if(!dirty) return 113;
    SendMessageW(app->source,EM_UNDO,0,0);
    capture_source();
    if(wcscmp(source[0],copy)) return 114;
    quick_find();
    SetWindowTextW(findBox,L"void");
    SendMessageW(app->source,EM_SETSEL,0,0);
    find_next(0); if(caret()!=4) return 115;
    find_next(0); if(caret()!=13) return 116;
    find_next(1); if(caret()!=4) return 117;
    find_next(1); if(caret()<=end) return 118;
    close_find();
    return 0;
}
static int icon_test(void) {
    if(!sprites || !atlas || !iconSize) return 107;
    DIBSECTION dib;
    if(!GetObjectW(sprites,sizeof dib,&dib)) return 108;
    GdiFlush();
    DWORD *bits=dib.dsBm.bmBits;
    for(int id=1;id<ICONS;id++) {
        int check=(id>=INSERT0 && id<INSERT0+NT) || id==PIN_ICON || id==FLOAT_ICON;
        for(int j=0;j<customBarCount;j++) for(const Action *a=extraBar[j]->actions;a->id;a++) if(a->id==id) check=1;
        if(!check) continue;
        for(int row=0;row<=1;row++) {
            int painted=0;
            for(int y=0;y<iconSize;y++) for(int x=0;x<iconSize;x++)
                if(bits[((row*iconSize+y)*ICONS+id)*iconSize+x]>>24) painted++;
            if(painted<10) return 120+id;
        }
    }
    if(_wgetenv(L"VISUALC_ICON_PREVIEW")) {
        FILE *file=_wfopen(L"build\\icons.bgra",L"wb");
        if(file) {
            fwrite(&iconSize,sizeof iconSize,1,file);
            fwrite(bits,4,ICONS*iconSize*iconSize,file);
            fclose(file);
        }
    }
    return 0;
}
/* Sign a release line with a temporary key and try to misuse it. */
static int signature_test(void) {
    struct { BCRYPT_ECCKEY_BLOB head; BYTE point[64]; } blob;
    BCRYPT_ALG_HANDLE alg=NULL; BCRYPT_KEY_HANDLE key=NULL; ULONG n=0; BYTE hash[32],sig[64];
    static const char release[]="VisualC 999.2.1 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    char line[260]; Update u={0};
    int ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_ECDSA_P256_ALGORITHM,NULL,0)>=0 && BCryptGenerateKeyPair(alg,&key,256,0)>=0 &&
        BCryptFinalizeKeyPair(key,0)>=0 && BCryptExportKey(key,NULL,BCRYPT_ECCPUBLIC_BLOB,(PUCHAR)&blob,sizeof blob,&n,0)>=0 &&
        sha256(release,sizeof release-1,hash) && BCryptSignHash(key,NULL,hash,32,sig,64,&n,0)>=0;
    int len=sprintf(line,"%s ",release+8);
    for(int i=0;i<64;i++) len+=sprintf(line+len,"%02x",sig[i]);
    ok=ok && parse_signed(&u,line,blob.point)==1 && u.major==999;
    line[0]='8'; ok=ok && parse_signed(&u,line,blob.point)==-1; line[0]='9';
    line[20]^=1; ok=ok && parse_signed(&u,line,blob.point)==-1; line[20]^=1;
    line[len-130]=0; ok=ok && parse_signed(&u,line,blob.point)==-1;
    if(key) BCryptDestroyKey(key);
    if(alg) BCryptCloseAlgorithmProvider(alg,0);
    return ok;
}
int paint_test(void) {
    if(!signature_test()) return 215;
    Update test={0};
    if(parse_update(&test,"999.2.1 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef")!=1 ||
       parse_update(&test,"0.0.0 bad")!=-1 || parse_update(&test,"0.0.0 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef")) return 214;
    int result=icon_test();
    if(result) return result;
    ShowWindow(frame,SW_SHOWNOACTIVATE);
    RedrawWindow(frame,NULL,NULL,RDW_ALLCHILDREN|RDW_INVALIDATE|RDW_UPDATENOW);
    HWND toolsWindow=pane[TOOLS];
    RECT rc;
    for (int j=0;j<120;j++) {
        SendMessageW(toolsWindow,WM_MOUSEMOVE,0,MAKELPARAM(dip(40),dip(68+(j%6)*29)));
        if (GetUpdateRect(canvas,NULL,FALSE) || GetUpdateRect(header,NULL,FALSE)) return 93;
        if (GetUpdateRect(toolsWindow,&rc,FALSE) && rc.bottom-rc.top>dip(180)) return 94;
        UpdateWindow(toolsWindow);
        SendMessageW(header,WM_MOUSEMOVE,0,MAKELPARAM(dip(24+(j%3)*34),dip(42)));
        if (GetUpdateRect(toolsWindow,NULL,FALSE) || GetUpdateRect(canvas,NULL,FALSE)) return 95;
        if (GetUpdateRect(header,&rc,FALSE) && rc.right-rc.left>dip(110)) return 96;
        UpdateWindow(header);
    }
    HBITMAP prior=sprites; HFONT priorFont=bold;
    for(int i=0;i<20;i++) {
        SetWindowPos(frame,NULL,0,0,dip(1010+i*3),dip(670+i),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        if (prior!=sprites || priorFont!=bold) return 119;
    }
    if(!valid_export(L"Hello_1") || valid_export(L"../bad") || valid_export(L"aux")) return 211;
    HWND dlg=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(102),frame,settings_dialog);
    if(!dlg || SendDlgItemMessageW(dlg,202,CB_GETCOUNT,0,0)!=forms ||
       SendDlgItemMessageW(dlg,203,CB_GETCOUNT,0,0)!=3 || SendDlgItemMessageW(dlg,204,CB_GETCURSEL,0,0)!=1) return 212;
    DestroyWindow(dlg);
    return folding_test();
}
#include "visual_test.inc"
#include "project_test.inc"
#include "kind_test.inc"
#include "widget_test.inc"
#include "safety_test.inc"
#include "checked_test.inc"
#include "lesson_test.inc"
#include "menu_test.inc"
#include "feature_test.inc"
#include "workspace_test.inc"
#include "code_test.inc"
int self_test(void) {
    open_self();
    if(hostFile!=1 || !view || !wcsstr(source[0],L"static void host_open")) return 220;
    host_open(0);
    if(hostFile || view || !valid_host_form(&doc)) return 221;
    if(host_document(path)!=0) return 231;
    for(int j=0;j<doc.count;j++) if(!wcscmp(doc.controls[j].name,L"chrome")) {
        select_item(j);
        if(!host_drill() || !wcsstr(path,L"MenuBar.form")) return 232;
        select_item(0);
        if(!host_drill() || !command_surface()) return 233;
        host_open(0);
        break;
    }
    if(_wgetenv(L"VISUALC_DOCS")) {
        SetWindowPos(frame,NULL,20,20,dip(1360),dip(900),SWP_NOZORDER);
        preview(frame,L"build\\shell-design.bgra");
    }
    /* Opening code hides the toolbox and moves the workspace. No old pixels
       may stay on the screen, not even until the next message. */
    ShowWindow(frame,SW_SHOWNORMAL); UpdateWindow(frame);
    for(int i=1;i<7;i++) {
        host_open(i&1);
        int wrong=stale_pixels(); if(wrong>200) { wprintf(L"%d stale pixels after switch %d\n",wrong,i); return 236; }
    }
    static const int panels[]={TOOLS,PROPERTIES,LAYOUT};
    for(int i=0;i<2*(int)_countof(panels);i++) {
        int p=panels[i/2]; toggle_panel(p,i&1);
        int wrong=stale_pixels(); if(wrong>200) { wprintf(L"%d stale pixels after panel %d %s\n",wrong,p,i&1?L"opens":L"closes"); return 237; }
    }
    for(int i=1;i<HOST_COUNT;i++) {
        host_open(i);
        if(hostFile!=i || view==host_visual(i) || !*source[0]) { wprintf(L"%s did not open: file %d of %d, view %d, %d characters, unsaved %d\n",host_files[i],hostFile,i,view,(int)wcslen(source[0]),dirty); return 222; }
        if(!view) {
            if(wcsstr(host_files[i],L"Settings.form")) preview(frame,L"build\\dialog-design.bgra");
            static Design copy;
            if(!check_surface(&doc) || !parse(serialize_page(&doc),&copy) ||
               !same_design(&doc,&copy)) return 227;
        }
    }
    /* Exercise a menu-to-handler jump and its F7 return path. */
    for(int i=0;i<HOST_COUNT;i++) if(!wcscmp(host_files[i],L"ide\\HelpMenu.form")) {
        host_open(i);
        if(!command_surface()) return 228;
        if(doc.count) {
            select_item(0);
            open_event();
            if(!view || !wcsstr(path,L"\\shell.inc") || !caret()) return 229;
            MSG back={0}; back.message=WM_KEYDOWN; back.wParam=VK_F7;
            ide_key(&back);
            if(hostFile!=i || view) return 230;
        }
    }
    host_open(1);
    preview(frame,L"build\\self.bgra");
    host_build(0);
    if(!job || WaitForSingleObject(job,120000)!=WAIT_OBJECT_0) return 223;
    DWORD result=1; GetExitCodeThread(job,&result); poll_build();
    if(result) return 224;
    wchar_t exe[180],args[220];
    swprintf_s(exe,180,L"%s\\VisualC.exe",hostDir);
    swprintf_s(args,220,L"\"%s\" --check-ui",exe);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if(!CreateProcessW(exe,args,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)) return 225;
    WaitForSingleObject(pi.hProcess,30000); GetExitCodeProcess(pi.hProcess,&result);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    return result?226:0;
}

/* Keep the developer's tree untouched. Exercise the real property commit,
   action assignment, atomic save, compiler and a second process. Only copy
   the files needed for a native self-build into a fresh test directory. */
static int extension_fixture(void) {
    wchar_t root[MAX_PATH],dst[MAX_PATH],tree[80];
    if(!GetCurrentDirectoryW(MAX_PATH,root) || wcslen(root)>MAX_PATH-110) return 0;
    swprintf_s(tree,80,L"build\\fixture%lu_%lu",GetCurrentProcessId(),GetTickCount());
    if(!CreateDirectoryW(tree,NULL)) return 0;
    PCWSTR dirs[]={L"ide",L"native",L"assets",L"build"};
    for(int i=0;i<4;i++) {
        swprintf_s(dst,MAX_PATH,L"%s\\%s",tree,dirs[i]);
        if(!CreateDirectoryW(dst,NULL)) return 0;
    }
    if(!source_catalog()) return 0;
    for(int i=0;i<formsEnd;i++) {
        if(i>=BASE_FILES && i<designEnd) continue;
        swprintf_s(dst,MAX_PATH,L"%s\\%s",tree,host_files[i]);
        if(!CopyFileW(host_files[i],dst,TRUE)) return 0;
    }
    extern int fixture_headers(PCWSTR);
    swprintf_s(dst,MAX_PATH,L"%s\\native\\clang-c",tree);
    if(!fixture_headers(dst)) return 0;
    swprintf_s(dst,MAX_PATH,L"%s\\assets\\VisualC.ico",tree);
    if(!CopyFileW(L"assets\\VisualC.ico",dst,TRUE)) return 0;
    swprintf_s(dst,MAX_PATH,L"%s\\build\\compiler.path",tree);
    if(GetFileAttributesW(L"build\\compiler.path")!=INVALID_FILE_ATTRIBUTES) {
        if(!CopyFileW(L"build\\compiler.path",dst,TRUE)) return 0;
    } else if(GetFileAttributesW(L"build\\compiler\\bin\\clang.exe")!=INVALID_FILE_ATTRIBUTES) {
        FILE *f=_wfopen(dst,L"wb");
        if(!f) return 0;
        fprintf(f,"%ls\\build\\compiler\n",root);
        if(fclose(f)) return 0;
    }
    return SetCurrentDirectoryW(tree);
}
static void fixture_caption(PCWSTR text) {
    SetWindowTextW(prop[1],text);
    SendMessageW(prop[1],EM_SETMODIFY,TRUE,0);
    commit(1);
}
int extension_test(int childMode) {
    if(childMode) {
        if(numberedCount<105 || builtExtensions[numberedCount-1].identity!=100000) return 263;
        command(EXT_BASE+numberedCount-1);
        wchar_t sparse[64]; GetWindowTextW(app->status,sparse,64);
        if(wcscmp(sparse,L"Sparse command")) return 264;
        int bound=0;
        for(int i=numberedCount;i<surfaceCount;i++) {
            const ExtSpec *e=builtExtensions+i;
            if(e->kind==EXT_DIALOG && e->role==104 && e->count && e->fields[0].action==EXT_BASE+numberedCount-1) {
                HWND dlg=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(104),frame,about_dialog);
                if(!dlg) return 278;
                note(L"Before dialog");
                SendDlgItemMessageW(dlg,e->fields[0].controlId,BM_CLICK,0,0);
                GetWindowTextW(app->status,sparse,64);
                DestroyWindow(dlg);
                if(wcscmp(sparse,L"Sparse command")) return 279;
                bound|=1;
            }
            if((e->kind==EXT_MENU || e->kind==EXT_BAR) && e->actions[0].id==EXT_BASE+numberedCount-1)
                bound|=e->kind==EXT_BAR?2:4;
        }
        if(bound!=7) return 280;
        HWND added=GetDlgItem(pane[PROPERTIES],FIELD_BASE+139);
        if(!added) return 265;
        int prior=showlog;
        SendMessageW(added,BM_CLICK,0,0);
        if(showlog==prior) return 266;
        SendMessageW(added,BM_CLICK,0,0);
        if(customBarCount<13 || customPaneCount<6) return 241;
        if(builtExtensions[0].kind!=EXT_COMMAND || builtExtensions[1].kind!=EXT_PANE ||
           builtExtensions[2].kind!=EXT_MENU || builtExtensions[3].kind!=EXT_BAR) return 241;
        if(wcscmp(menus[MENU_COUNT-1].name,L"Actions") || menus[MENU_COUNT-1].actions->id!=EXT_BASE) return 242;
        set_theme(app,2);
        SetWindowPos(frame,NULL,20,20,dip(1400),dip(860),SWP_NOZORDER);
        arrange();
        HWND dock=NULL;
        for(int i=FIRST_PANE;i<PANELS;i++) if(i==FIRST_PANE) dock=pane[i];
        if(!dock || GetParent(dock)!=frame || !GetDlgItem(dock,FIELD_BASE+1)) return 243;
        int beforeLog=showlog;
        SendDlgItemMessageW(dock,FIELD_BASE+1,BM_CLICK,0,0);
        wchar_t status[256]; GetWindowTextW(app->status,status,256);
        if(showlog==beforeLog || wcscmp(status,L"Handler called")) return 244;
        int hit=custom_strip(NULL,stripTitle[0]+6,stripTop[0]+6,NULL);
        if(hit!=EXT_BASE || !lookup(hit)) return 245;
        command(hit);
        if(showlog!=beforeLog) return 246;
        command(EXT_BASE+3);
        if(stripTop[0]!=-1) return 247;
        command(EXT_BASE+3);
        dock_panel(FIRST_PANE,1);
        if(GetWindowLongPtrW(dock,GWL_STYLE)&WS_CHILD) return 248;
        dock_panel(FIRST_PANE,0);
        SendMessageW(dock,WM_CLOSE,0,0);
        if(checked(EXT_BASE+1)) return 249;
        command(EXT_BASE+1);
        if(!checked(EXT_BASE+1) || GetParent(dock)!=frame) return 250;
        /* The additional fixtures force horizontal packing, toolbar
           overflow and a dock stack deeper than the small screen allows. */
        SetWindowPos(frame,NULL,0,0,dip(1020),dip(660),SWP_NOZORDER|SWP_NOMOVE);
        arrange();
        int second=builtExtensions[9].index,lastPane=builtExtensions[8].index;
        if(overflowTop<0 || stripTop[second]!=stripTop[0] || stripLeft[second]<=stripLeft[0] || !collapsed[lastPane]) return 255;
        if(custom_strip(NULL,stripLeft[second]+stripTitle[second]+5,stripTop[second]+6,NULL)!=OUTPUT) return 256;
        command(EXT_BASE+8);
        if(collapsed[lastPane] || !checked(EXT_BASE+8) || cw<200 || ch<300) return 257;
        for(int i=FIRST_PANE+1;i<PANELS;i++) hidden[i]=1;
        for(int i=1;i<customBarCount;i++) barHidden[i]=1;
        SetWindowPos(frame,NULL,20,20,dip(1400),dip(860),SWP_NOZORDER);
        arrange();
        preview(frame,L"build\\extensions.bgra");
        return 0;
    }
    if(!extension_fixture()) return 234;
    open_self();
    command(NEWCOMMAND);
    if(design_kind()!=EXT_COMMAND) return 235;
    fixture_caption(L"Show log");
    if(!host_save()) return 236;
    int kinds[]={EXT_PANE,EXT_MENU,EXT_BAR};
    PCWSTR captions[]={L"Quick tools",L"Actions",L"Workspace"};
    for(int i=0;i<3;i++) {
        if(!create_surface(kinds[i])) return 237;
        fixture_caption(captions[i]);
        select_item(i?0:1);
        assign_command(command_info(L"custom00"));
        if(!current() || wcscmp(current()->text,L"Show log") || !host_save()) return 238;
    }
    for(int j=0;j<5;j++) if(!create_surface(EXT_PANE)) return 258;
    for(int j=0;j<12;j++) if(!create_surface(EXT_BAR)) return 259;
    /* Cross the former inventory boundary, then leave a very large gap.
       These files live only in the isolated self-build fixture. */
    for(int i=21;i<=104;i++) {
        wchar_t file[80];
        swprintf_s(file,80,L"ide\\Custom%02dCommand.form",i==104?100000:i);
        if(!write_file(file,L"Stress|1 340 240 0 0 1 1\nLabel result 8 48 324 26 x - Sparse command\n")) return 267;
    }
    if(!source_catalog() || !command_info(L"custom100000")) return 268;
    for(int i=designEnd;i<formsEnd;i++)
        if(!wcscmp(host_files[i],L"ide\\Properties.form")) host_open(i);
    if(surface_kind()!=EXT_PANE) return 269;
    for(int j=0;j<140;j++) {
        add(0,10,360,NULL);
        assign_command(command_info(L"custom00"));
    }
    if(!host_save()) return 270;
    /* Use the same saved binding in native menu, toolbar and dialog hosts. */
    PCWSTR targets[]={L"ide\\HelpMenu.form",L"ide\\StandardBar.form",L"ide\\About.form"};
    for(int n=0;n<3;n++) {
        for(int i=designEnd;i<formsEnd;i++) if(!wcscmp(host_files[i],targets[n])) host_open(i);
        if(wcscmp(host_files[hostFile],targets[n])) return 276;
        add(0,0,0,NULL);
        assign_command(command_info(L"custom100000"));
        if(!host_save()) return 277;
    }
    /* Renaming the command must leave all three existing bindings intact. */
    host_open(BASE_FILES);
    fixture_caption(L"Toggle build log");
    if(!host_save()) return 239;
    edit_handler();
    if(!view || !wcsstr(path,L"Custom00Command.inc")) return 253;
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L"note(L\"Handler called\");");
    if(!dirty || !host_save()) return 254;
    host_build(0);
    if(!job || WaitForSingleObject(job,120000)!=WAIT_OBJECT_0) return 240;
    DWORD result=1; GetExitCodeThread(job,&result); poll_build();
    if(result) return 251;
    wchar_t exe[180],args[220];
    swprintf_s(exe,180,L"%s\\VisualC.exe",hostDir);
    swprintf_s(args,220,L"\"%s\" --extension-child",exe);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if(!CreateProcessW(exe,args,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)) return 252;
    WaitForSingleObject(pi.hProcess,30000); GetExitCodeProcess(pi.hProcess,&result);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    return (int)result;
}
