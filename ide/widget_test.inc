/* The designer side of tab controls, then every newer control in a running
   program that gets clicks and keys like from a person. */
static int place_all(void) {
    static const struct { int k,x,y; PCWSTR text; } all[]={{1,16,8,L"0"},{0,352,8,L"Check"},{KT_TABS,16,48,L"General|Details"},{2,40,104,L""},{0,40,104,L"Second"},
        {KT_PROGRESS,352,64,L"40"},{KT_SLIDER,352,96,L"40"},{KT_NUMBER,352,136,L"1"},{KT_DATE,480,136,L"2028-02-29"},{KT_CALENDAR,352,184,L"2027-03-15"},
        {KT_LIST,16,264,L"Ann;31|Ben;28"},{KT_TREE,16,440,L"Fruit|>Apple|>Pear|Vegetables|>Carrot"},{KT_RICH,232,440,L"Text"},{KT_LINK,480,8,L"Link"},{KT_STATUS,0,0,L"Ready|Line 1"},{5,528,440,L"Coffee|Milk|Juice"}};
    doc.width=680; doc.height=640;
    for(int i=0;i<(int)_countof(all);i++) {
        if(i==4) doc.controls[2].turned=2;
        add(all[i].k,all[i].x,all[i].y,NULL); Widget *a=doc.controls+doc.count-1; wcscpy(a->text,all[i].text);
        if(i>1) wcscpy(a->event,L"moved");
    }
    wcscpy(doc.controls[1].event,L"checks"); doc.controls[2].turned=0; select_item(-1);
    return doc.count==(int)_countof(all);
}
static int pages_test(void) {
    dirty=0; new_click(app); doc.width=640; doc.height=480;
    add(KT_TABS,16,16,NULL); add(2,40,80,NULL);
    Widget *c=doc.controls; if(wcscmp(c[1].holder,c[0].name) || c[1].page!=1) return 350;
    metrics(); int hx=dip(ox+z(c[0].x+tab_width(c,0)+10)),hy=dip(oy+z(c[0].y+12));
    SendMessageW(canvas,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(hx,hy)); SendMessageW(canvas,WM_LBUTTONUP,0,MAKELPARAM(hx,hy));
    if(page_now(doc.controls)!=2 || on_page(1) || hit(50,90)) return 351;
    add(0,40,80,NULL); c=doc.controls; if(c[2].page!=2 || hit(50,90)!=2) return 352;
    select_item(1); if(page_now(doc.controls)!=1 || hit(50,90)!=1) return 353;
    /* Everything moves with the tab control, also the page behind. */
    select_item(0); remember(); doc.controls[0].x+=64; doc.controls[0].y+=32; changed(); c=doc.controls;
    if(c[1].x!=104 || c[1].y!=112 || c[2].x!=104 || c[2].y!=112 || !*c[2].holder) return 354;
    command(UNDO); c=doc.controls; if(c[1].x!=40 || c[0].x!=16) return 355;
    command(REDO); select_item(0);
    SetWindowTextW(prop[0],L"book"); SendMessageW(prop[0],EM_SETMODIFY,TRUE,0); commit(0); c=doc.controls;
    if(wcscmp(c[0].name,L"book") || wcscmp(c[1].holder,L"book") || wcscmp(c[2].holder,L"book")) return 356;
    copy_items(); paste_items(copied,copiedCount); c=doc.controls;
    if(doc.count!=6 || wcscmp(c[4].holder,c[3].name) || wcscmp(c[5].holder,c[3].name) || c[4].page!=1 || c[5].page!=2 || !wcscmp(c[3].name,L"book")) return 357;
    /* Files keep the pages. */
    wchar_t base[MAX_PATH]; GetFullPathNameW(jobdir,MAX_PATH,base,NULL); CreateDirectoryW(base,NULL); wcscat(base,L"\\pages.visualc");
    if(!store_page() || !write_project(base)) return 358;
    dirty=0; load_project(base); c=doc.controls; if(doc.count!=6 || wcscmp(c[2].holder,L"book") || c[2].page!=2) return 359;
    /* Dropped outside, a control belongs to the form again. */
    select_item(1); remember(); doc.controls[1].x=480; doc.controls[1].y=416; changed(); if(*doc.controls[1].holder) return 360;
    command(UNDO); select_item(0); DWORD confirm=options.confirmRemove; options.confirmRemove=0; erase(); options.confirmRemove=confirm;
    if(doc.count!=3) return 361;
    for(int i=0;i<doc.count;i++) if(!wcscmp(doc.controls[i].name,L"book") || !wcscmp(doc.controls[i].holder,L"book")) return 362;
    return 0;
}
static int counted(int id,int least) {
    wchar_t s[100];
    for(int i=0;i<60;i++) { SendMessageW(GetDlgItem(testWindow,id),WM_GETTEXT,100,(LPARAM)s); if(_wtoi(s)>=least) return _wtoi(s); Sleep(20); }
    return -1;
}
static void press(HWND w,int x,int y) {
    double s=GetDpiForWindow(w)/96.0; LPARAM at=MAKELPARAM((int)(x*s),(int)(y*s));
    /* Trees and tables wait for the release themselves, so it must be queued. */
    PostMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,at); PostMessageW(w,WM_LBUTTONUP,0,at); SendMessageW(w,WM_NULL,0,0); Sleep(30);
}
static int widget_run(int theme,PCWSTR picture) {
    wchar_t text[700]; int n=0;
    dirty=0; new_click(app); if(!place_all()) return 365;
    settings.theme=theme; wcscpy(doc.title,L"Widgets");
    if(!read_file(L"Counter\\widgets.c",source[0]) || !launch_fixture()) { static wchar_t log[6000]; GetWindowTextW(output,log,6000); _putws(log); return 366; }
    #define AT(i) GetDlgItem(testWindow,100+(i))
    SendMessageW(AT(1),BM_CLICK,0,0); SendMessageW(AT(0),WM_GETTEXT,700,(LPARAM)text);
    if(wcscmp(text,L"All passed")) { _putws(text); end_fixture(); return 367; }
    #define ONE(code) if(counted(100,n+1)!=n+1) { SendMessageW(AT(0),WM_GETTEXT,700,(LPARAM)text); wprintf(L"%s after %d\n",text,n); end_fixture(); return code; } n++;
    press(AT(2),120,12); ONE(368) if(!IsWindowVisible(AT(4)) || IsWindowVisible(AT(3))) { end_fixture(); return 369; }
    SendMessageW(AT(2),WM_KEYDOWN,VK_LEFT,0); ONE(370) if(!IsWindowVisible(AT(3))) { end_fixture(); return 371; }
    press(AT(6),100,16); ONE(372) if(abs((int)SendMessageW(AT(6),SBM_GETPOS,0,0)-50)>2) { end_fixture(); return 373; }
    SendMessageW(AT(6),WM_KEYDOWN,VK_HOME,0); ONE(374)
    press(AT(7),100,8); ONE(375) if(SendMessageW(AT(7),SBM_GETPOS,0,0)!=6) { end_fixture(); return 376; }
    SendMessageW(FindWindowExW(AT(7),NULL,L"EDIT",NULL),WM_KEYDOWN,VK_DOWN,0); ONE(377)
    /* The fifteenth is a Monday. One key is one day, and one click one date. */
    SendMessageW(AT(9),WM_KEYDOWN,VK_RIGHT,0); ONE(378) SendMessageW(AT(9),WM_GETTEXT,100,(LPARAM)text); if(wcscmp(text,L"2027-03-16")) { end_fixture(); return 379; }
    press(AT(9),120,145); ONE(380)
    press(AT(8),20,16); Sleep(200);
    HWND popup=FindWindowW(L"VisualC.Popup",NULL); if(!popup || !IsWindowVisible(popup)) { end_fixture(); return 381; }
    preview(popup,theme==2?L"build\\datepicker.bgra":L"build\\datepicker-light.bgra");
    press(popup,120,150); ONE(382) if(IsWindow(popup)) { end_fixture(); return 383; }
    press(AT(10),60,62); ONE(384) press(AT(11),80,12+26); ONE(385)
    SendMessageW(AT(12),WM_CHAR,'x',0); ONE(386)
    press(AT(13),8,14); ONE(387) press(AT(14),30,14); ONE(388)
    if(SendMessageW(AT(10),LB_GETCURSEL,0,0)!=1) { end_fixture(); return 389; }
    /* Disabled controls stay readable and ignore clicks. */
    press(AT(2),120,12); ONE(390)
    press(AT(2),20,12); ONE(391)
    Sleep(150); preview(testWindow,picture); end_fixture(); return 0;
    #undef ONE
    #undef AT
}
static int widget_test(void) {
    int r=pages_test(); watchFixture=0; if(!r) r=widget_run(1,L"build\\widgets-light.bgra"); watchFixture=1; if(!r) r=widget_run(2,L"build\\widgets.bgra");
    return r;
}
