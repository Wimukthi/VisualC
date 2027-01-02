/* Docking, the gaps between panels, tabs, the start page, toolbars of your
   own and the right-click menu of every area. */
static void point_at(HWND w,UINT msg,int x,int y) { SendMessageW(w,msg,msg==WM_MOUSEMOVE?MK_LBUTTON:0,MAKELPARAM(dip(x),dip(y))); }
static void pull(HWND w,int x,int y,int dx,int dy) {
    point_at(w,WM_LBUTTONDOWN,x,y); point_at(w,WM_MOUSEMOVE,x+dx/2,y+dy/2); point_at(w,WM_MOUSEMOVE,x+dx,y+dy); point_at(w,WM_LBUTTONUP,x+dx,y+dy);
}
static RECT stand(HWND w) { RECT r; GetWindowRect(w,&r); MapWindowPoints(NULL,frame,(POINT *)&r,2); return (RECT){logical(r.left),logical(r.top),logical(r.right),logical(r.bottom)}; }
static int span_x(HWND w) { RECT r=stand(w); return r.right-r.left; }
static int span_y(HWND w) { RECT r=stand(w); return r.bottom-r.top; }
/* A timer reads the menu that the click opened, then closes it. */
static wchar_t menuWords[2000]; static int menuSeenItems;
static VOID CALLBACK menu_reader(HWND w,UINT msg,UINT_PTR id,DWORD time) {
    (void)w; (void)msg; (void)id; (void)time; HWND open=FindWindowW(L"#32768",NULL); static int waits;
    if(!open) { if(++waits>40) { waits=0; EndMenu(); } return; }
    waits=0; HMENU menu=(HMENU)SendMessageW(open,0x01E1 /* MN_GETHMENU */,0,0);
    for(int i=0;i<GetMenuItemCount(menu);i++) {
        MENUITEMINFOW item={.cbSize=sizeof item,.fMask=MIIM_DATA}; GetMenuItemInfoW(menu,(UINT)i,TRUE,&item);
        const Action *a=(const Action *)item.dwItemData; if(a && a->name) { wcscat_s(menuWords,2000,a->name); wcscat_s(menuWords,2000,L"|"); menuSeenItems++; }
    }
    EndMenu();
}
static int menu_has(HWND w,UINT msg,int x,int y,PCWSTR word) {
    *menuWords=0; menuSeenItems=0; UINT_PTR timer=SetTimer(NULL,0,60,menu_reader);
    SetForegroundWindow(frame);
    if(msg==WM_CONTEXTMENU) { POINT p={dip(x),dip(y)}; ClientToScreen(w,&p); SendMessageW(w,msg,(WPARAM)w,MAKELPARAM(p.x,p.y)); } else point_at(w,msg,x,y);
    KillTimer(NULL,timer);
    if(wcsstr(menuWords,word)) return 1;
    wprintf(L"No “%s” in %s\n",word,menuWords); return 0;
}
int workspace_test(void) {
    set_theme(app,2); ShowWindow(frame,SW_SHOWNORMAL); options.remember=0;
    SetWindowPos(frame,NULL,20,20,dip(1280),dip(860),SWP_NOZORDER);
    /* Nothing may wait for its paint after the window appears or grows. */
    ShowWindow(frame,SW_HIDE); ShowWindow(frame,SW_SHOWNORMAL);
    for(int i=0;i<2;i++) {
        if(GetUpdateRect(frame,NULL,FALSE) || GetUpdateRect(canvas,NULL,FALSE) || GetUpdateRect(header,NULL,FALSE)) return 560+i;
        for(int p=0;p<FIRST_PANE;p++) if(IsWindowVisible(pane[p]) && GetUpdateRect(pane[p],NULL,FALSE)) return 562+p;
        RECT r; GetWindowRect(frame,&r); SetWindowPos(frame,NULL,0,0,r.right-r.left+dip(40),r.bottom-r.top+dip(30),SWP_NOMOVE|SWP_NOZORDER);
    }
    command(RESET); preview(frame,L"build\\dock-start.bgra");
    /* The edge of a side, and the gap between two panels of it. */
    RECT left=stand(pane[TOOLS]),right=stand(pane[PROPERTIES]); int w=span_x(pane[TOOLS]),c=cw;
    pull(frame,left.right+2,300,60,0); if(abs(span_x(pane[TOOLS])-w-60)>1 || abs(cw-c+60)>1) return 501;
    w=span_x(pane[PROPERTIES]); pull(frame,right.left-3,300,-80,0); if(abs(span_x(pane[PROPERTIES])-w-80)>1) return 502;
    int h=span_y(pane[PROJECT]); RECT r=stand(pane[PROJECT]); pull(frame,r.left+40,r.bottom+2,0,50);
    if(abs(span_y(pane[PROJECT])-h-50)>1) { wprintf(L"%d to %d\n",h,span_y(pane[PROJECT])); return 503; }
    /* No drag can squeeze a panel or the designer away. */
    pull(frame,left.right+62,300,2000,0); if(cw<CANVAS_WIDTH-1 || span_x(pane[PROPERTIES])<100) return 504;
    r=stand(pane[TOOLS]); point_at(frame,WM_LBUTTONDBLCLK,r.right+2,300); if(span_x(pane[TOOLS])!=left.right-left.left) return 505;
    /* Columns and help area of Properties. */
    select_item(-1); int name=nameAt; pull(pane[PROPERTIES],nameAt,ROWS_TOP+20,40,0); if(nameAt!=name+40) return 506;
    GetClientRect(pane[PROPERTIES],&r); h=logical(r.bottom); int help=help_height(h); pull(pane[PROPERTIES],60,h-help,0,-40); if(abs(help_height(h)-help-40)>1) return 507;
    preview(frame,L"build\\dock-wide.bgra");
    /* Drop panels on others: as a tab, above, and at the bottom edge. */
    r=stand(pane[PROPERTIES]); Drop d; if(!drop_target((r.left+r.right)/2,(r.top+r.bottom)/2,&d) || d.where!=DROP_TAB) return 508;
    drop_panel(TOOLS,&d); if(cell_of(TOOLS)!=cell_of(PROPERTIES) || cells[cell_of(TOOLS)].front!=TOOLS || IsWindowVisible(pane[PROPERTIES])) return 509;
    RECT tab; if(!tab_rect(cells+cell_of(TOOLS),PROPERTIES,&tab)) return 510;
    point_at(frame,WM_LBUTTONDOWN,tab.left+10,tab.top+8); point_at(frame,WM_LBUTTONUP,tab.left+10,tab.top+8); if(!IsWindowVisible(pane[PROPERTIES]) || IsWindowVisible(pane[TOOLS])) return 511;
    preview(frame,L"build\\dock-tabs.bgra");
    if(!drop_target(canvasLeft+cw/2,workTop+workHeight-20,&d) || d.side!=SIDE_BOTTOM) return 512;
    drop_panel(LAYOUT,&d); showlog=1; log_show(); arrange(); if(span_x(pane[LAYOUT])!=cw) return 513;
    r=stand(pane[PROJECT]); if(!drop_target(r.left+20,r.top+4,&d) || d.where!=DROP_BEFORE) return 514;
    drop_panel(TOOLS,&d); if(stand(pane[TOOLS]).bottom>stand(pane[PROJECT]).top) return 515;
    preview(frame,L"build\\dock-bottom.bgra"); { int wrong=stale_pixels(); if(wrong>200) { wprintf(L"%d stale pixels\n",wrong); return 516; } }
    h=span_y(output); r=stand(output); pull(frame,r.left+200,r.top-LOG_HEAD-3,0,-40); if(abs(span_y(output)-h-40)>1) return 517;
    /* Everything returns from the file. */
    panelFile=L"build\\panels-test.ini"; static const int mine[]={NEW,SAVE,-1,FUNCTIONS,RUN}; set_bar(0,mine,5); arrange();
    Dock kept[4]; memcpy(kept,docks,sizeof kept); int names=nameWidth; panel_settings(1); set_bar(0,NULL,0); command(RESET); if(docks[TOOLS].side!=SIDE_LEFT || nameWidth) return 518;
    panel_settings(0); arrange(); DeleteFileW(panelFile); panelFile=L"build\\panels.ini";
    for(int i=0;i<4;i++) if(kept[i].side!=docks[i].side || kept[i].cell!=docks[i].cell || kept[i].span!=docks[i].span) return 519;
    int ids[BAR_ROOM]; if(nameWidth!=names || bar_list(0,ids)!=5 || memcmp(ids,mine,sizeof mine)) return 520;
    preview(frame,L"build\\bars.bgra"); set_bar(0,NULL,0); showlog=0; command(RESET);
    HWND dialog=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(115),frame,bars_dialog); if(!dialog) return 521;
    int before_=barDraft[0].n; SendDlgItemMessageW(dialog,903,LB_SETCURSEL,1,0); bar_remove(dialog); bar_insert(dialog,FUNCTIONS); bar_shift(dialog,-1); if(barDraft[0].n!=before_ || barDraft[0].ids[0]==FUNCTIONS) { wprintf(L"%d %d\n",before_,barDraft[0].n); return 522; }
    SetDlgItemTextW(dialog,901,L"align"); preview(dialog,L"build\\customize.bgra"); DestroyWindow(dialog);
    /* A project with many files scrolls in the explorer. */
    dirty=0; new_click(app); for(int i=0;i<4;i++) add_form();
    for(int i=0;i<5;i++) pages[i].fold=1;
    goto_page(0,0);
    RECT box_; GetClientRect(pane[PROJECT],&box_); int high=logical(box_.bottom); List l; if(!list_of(PROJECT,1,high,&l) || tree_rows()!=20) return 523;
    SendMessageW(pane[PROJECT],WM_MOUSEWHEEL,MAKEWPARAM(0,(WORD)-1200),0); UpdateWindow(pane[PROJECT]); if(treeTop<1) return 524;
    preview(frame,L"build\\tree.bgra");
    /* Every area offers its own commands. */
    int grid_=grid; (void)grid_;
    add(0,40,40,NULL); order_items();
    if(!menu_has(canvas,WM_RBUTTONUP,ox+z(44),oy+z(44),L"Duplicate")) return 530;
    if(!menu_has(canvas,WM_RBUTTONUP,20,12,L"Close the others")) return 531;
    switch_view(1); arrange_tabs();
    if(!menu_has(canvas,WM_RBUTTONUP,6,TAB_HEIGHT+nav_height()+30,L"Toggle Breakpoint")) return 532;
    if(!menu_has(app->source,WM_CONTEXTMENU,60,20,L"Paste") || wcsstr(menuWords,L"Toggle Breakpoint|Remove")) return 533;
    switch_view(0);
    if(!menu_has(pane[PROJECT],WM_RBUTTONUP,80,uiExplorer_files.y+12,L"Show in folder")) return 534;
    if(!menu_has(pane[PROJECT],WM_RBUTTONUP,40,12,L"Float")) return 535;
    if(!menu_has(pane[TOOLS],WM_RBUTTONUP,60,75,L"Add to the form")) return 536;
    if(!menu_has(header,WM_RBUTTONUP,24,42,L"Customize Toolbars")) return 537;
    showlog=1; arrange(); if(!menu_has(output,WM_CONTEXTMENU,30,20,L"Clear the log")) return 538;
    select_item(0); if(!menu_has(sheet,WM_RBUTTONUP,40,10,L"Reset")) return 539;
    showlog=0; arrange();
    /* No project: one page, and no command that needs a project. */
    dirty=0; command(CLOSEPROJECT); if(!closed || enabled(SAVE) || enabled(RUN) || !enabled(NEW) || IsWindowVisible(pane[PROPERTIES]) || IsWindowVisible(app->source)) return 540;
    preview(frame,L"build\\closed.bgra");
    MSG key={.hwnd=canvas,.message=WM_KEYDOWN,.wParam=VK_DELETE}; if(!ide_key(&key) || doc.count) return 541;
    if(!menu_has(canvas,WM_RBUTTONUP,200,200,L"Open Project") || menuSeenItems!=3) return 542;
    set_theme(app,1); preview(frame,L"build\\closed-light.bgra");
    new_click(app); if(closed || !IsWindowVisible(pane[PROPERTIES]) || !enabled(SAVE)) return 543;
    /* The log of a program that runs and ends. */
    add(0,40,40,NULL); showlog=1; arrange(); start_build(0); if(!job || WaitForSingleObject(job,120000)!=WAIT_OBJECT_0) return 550;
    poll_build(); if(!child || !logShown || !wcsstr(logText,L"Compiling") || !wcsstr(logText,L"Build succeeded") || !wcsstr(logText,L"Started ")) { _putws(logText); return 551; }
    WaitForInputIdle(child,5000); testWindow=NULL; for(int i=0;i<100 && !testWindow;i++) { EnumWindows(find_app,GetProcessId(child)); if(!testWindow) Sleep(50); } if(!testWindow) { _putws(logText); return 552; }
    PostMessageW(testWindow,WM_CLOSE,0,0); WaitForSingleObject(child,5000); SendMessageW(frame,WM_TIMER,43,0);
    if(!wcsstr(logText,L"exit code 0") || !wcsstr(logText,L"It ran for")) { _putws(logText); return 553; }
    preview(frame,L"build\\log-light.bgra"); set_theme(app,2); preview(frame,L"build\\log.bgra");
    /* A place in the log opens the code. */
    log_text(L"Form1.c:3:5: error: example\r\n"); switch_view(0);
    if(!open_log_row(output,(int)SendMessageW(output,EM_GETLINECOUNT,0,0)-2) || view!=1) return 554;
    dirty=0; showlog=0; arrange(); return 0;
}
