/* Tabs, the property sheet and the built-in functions, checked through the
   same windows and generated programs that people use. */
static HWND foundDialog;
static BOOL CALLBACK find_dialog(HWND w,LPARAM id) {
    DWORD owner; wchar_t cls[32]; GetWindowThreadProcessId(w,&owner); GetClassNameW(w,cls,32);
    if(owner!=(DWORD)id || wcscmp(cls,L"#32770") || !IsWindowVisible(w)) return TRUE;
    foundDialog=w; return FALSE;
}
static HWND wait_dialog(HWND not) {
    for(int i=0;i<200;i++) {
        foundDialog=NULL; EnumWindows(find_dialog,GetProcessId(child));
        /* A disabled box ignores whoever is typing at this computer. */
        if(foundDialog && foundDialog!=not) { EnableWindow(foundDialog,FALSE); Sleep(120); return foundDialog; }
        Sleep(25);
    }
    return NULL;
}
static int sheet_index(PCWSTR name) {
    for(int i=0;i<sheetCount;i++) if(!wcscmp(sheetRows[i]->label,name)) return i;
    return -1;
}
/* Type a value the way a person does, through the borrowed edit box. */
static int type_row(PCWSTR name,PCWSTR value) {
    wchar_t now[130]; int i=sheet_index(name);
    if(i<0) return 0;
    pick_row(i); open_cell(i,0); SetWindowTextW(sheetEdit,value); close_cell(1);
    row_text(sheetRows[i],now,130); return !wcscmp(now,value);
}
static int tab_named(PCWSTR name) {
    arrange_tabs();
    for(int i=0;i<tabCount;i++) if(!wcscmp(tabs[i].text,name)) return i;
    return -1;
}
static int click_tab(int i,int close) {
    int x=tabs[i].x+(close?tabs[i].w-TAB_ROOM/2:12);
    SendMessageW(canvas,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(dip(x),dip(16))); SendMessageW(canvas,WM_LBUTTONUP,0,MAKELPARAM(dip(x),dip(16)));
    arrange_tabs(); return tabCount;
}
static int tab_test(void) {
    dirty=0; new_click(app); arrange_tabs();
    if(tabCount!=3 || tab_named(L"Form1.form") || tab_named(L"Form1.c")!=1) return 231;
    if(!add_extra(L"helper.c") || tab_named(L"helper.c")!=3 || view!=3) return 232;
    /* Closing the tab on screen moves to a neighbor and keeps the file. */
    if(click_tab(3,1)!=3 || view!=2 || extraCount!=1) return 233;
    if(click_tab(1,1)!=2 || tab_named(L"Form1.c")>=0 || view!=2) return 234;
    SendMessageW(canvas,WM_MBUTTONUP,0,MAKELPARAM(dip(tabs[1].x+9),dip(9))); arrange_tabs();
    if(tabCount!=1 || view) return 235;
    close_current_tab(); arrange_tabs();
    if(tabCount!=1) return 236;
    switch_view(1); arrange_tabs();
    if(tabCount!=2 || tab_named(L"Form1.c")!=1) return 237;
    open_extra(0); arrange_tabs();
    if(tabCount!=3 || view!=3 || tab_named(L"helper.c")<0) return 238;
    MSG key={app->source,WM_KEYDOWN,VK_F4,0}; BYTE state[256]={0}; state[VK_CONTROL]=0x80; SetKeyboardState(state);
    int used=ide_key(&key); state[VK_CONTROL]=0; SetKeyboardState(state); arrange_tabs();
    return used && tabCount==2 && extraCount==1?0:239;
}
static int sheet_test(void) {
    wchar_t text[130];
    dirty=0; new_click(app); add(2,24,24,NULL); add(0,24,72,NULL); select_item(0);
    for(int k=0;k<NT;k++) if(!*help_for(tools[k].type)->help || wcscmp(help_for(tools[k].type)->type,tools[k].type)) return 241;
    if(sheet_index(L"Password")<0 || sheet_index(L"Default")>=0) return 242;
    if(!type_row(L"Placeholder",L"100% of your name") || !type_row(L"Back color",L"#102030") || !type_row(L"Font",L"Georgia") || !type_row(L"Font size",L"20")) return 243;
    if(type_row(L"Font size",L"900") || doc.controls[0].font!=20) return 244;
    open_cell(sheet_index(L"Password"),0);
    if(!(doc.controls[0].style&256)) return 245;
    GetWindowTextW(hint,text,130);
    if(wcsncmp(text,L"Font size",9)) return 246;
    undo_click(app);
    if(doc.controls[0].style&256) return 247;
    /* Two selected controls: only properties they share change on both. */
    lead_item(1); collect_rows();
    if(!type_row(L"Tooltip",L"Both") || wcscmp(doc.controls[0].tip,L"Both") || wcscmp(doc.controls[1].tip,L"Both")) return 248;
    open_cell(sheet_index(L"Default"),0);
    if(!(doc.controls[1].style&65536) || doc.controls[0].style&65536) return 249;
    /* Delete in the sheet must never remove the control. */
    MSG key={sheet,WM_KEYDOWN,VK_DELETE,0}; ide_key(&key);
    if(doc.count!=2) return 250;
    select_item(-1);
    if(sheet_index(L"Opacity")<0 || !type_row(L"Opacity",L"90")) return 251;
    wchar_t *saved=serialize_page(&doc); Design again={0};
    if(!saved || !parse(saved,&again) || wcscmp(again.controls[0].cue,L"100% of your name") || again.controls[0].back!=0x102031 || again.opacity!=90) return 252;
    free(again.controls); return 0;
}
static int function_test(void) {
    wchar_t text[700];
    dirty=0; new_click(app); add(1,16,16,NULL); add(0,16,80,NULL); add(0,160,80,NULL);
    doc.controls[0].w=400; wcscpy(doc.controls[1].event,L"checks"); wcscpy(doc.controls[2].event,L"ask");
    if(!read_file(L"Counter\\functions.c",source[0]) || !launch_fixture()) { static wchar_t log[6000]; GetWindowTextW(output,log,6000); _putws(log); return 261; }
    SendMessageW(GetDlgItem(testWindow,101),BM_CLICK,0,0);
    SendMessageW(GetDlgItem(testWindow,100),WM_GETTEXT,700,(LPARAM)text);
    if(wcscmp(text,L"All passed")) { _putws(text); end_fixture(); return 262; }
    PostMessageW(GetDlgItem(testWindow,102),BM_CLICK,0,0);
    HWND first=wait_dialog(NULL); if(!first) return 263;
    preview(first,L"build\\inputbox.bgra");
    PostMessageW(first,WM_COMMAND,IDOK,0);
    HWND second=wait_dialog(first); if(!second) return 264;
    preview(second,L"build\\msgbox.bgra");
    PostMessageW(second,WM_COMMAND,IDYES,0);
    int ok=0; for(int i=0;i<100 && !ok;i++) { Sleep(20); ok=fixture_text(100,L"Ada 0 6"); }
    if(!ok) { GetWindowTextW(GetDlgItem(testWindow,100),text,700); wprintf(L"The label shows: %s\n",text); }
    end_fixture(); return ok?0:265;
}
static int booking_test(void) {
    wchar_t base[MAX_PATH],tag[100]; GetFullPathNameW(L"Examples\\Booking.visualc",MAX_PATH,base,NULL);
    dirty=0; load_project(base);
    if(wcscmp(doc.title,L"Table booking")) return 271;
    SetWindowPos(frame,NULL,20,20,dip(1400),dip(940),SWP_NOZORDER);
    select_item(2); pick_row(sheet_index(L"Placeholder"));
    preview(frame,L"build\\properties.bgra");
    select_item(-1);
    if(!launch_fixture()) return 272;
    HWND guests=GetDlgItem(testWindow,107),name=GetDlgItem(testWindow,102),button=GetDlgItem(testWindow,116);
    int low,high; GetScrollRange(guests,SB_CTL,&low,&high);
    if(low!=1 || high!=12) { end_fixture(); return 273; }
    SendMessageW(testWindow,WM_HSCROLL,SB_PAGEDOWN,(LPARAM)guests);
    int ok=fixture_text(108,L"6") && SendMessageW(name,EM_GETLIMITTEXT,0,0)==60 && !(GetWindowLongPtrW(testWindow,GWL_STYLE)&WS_MAXIMIZEBOX);
    SendMessageW(name,WM_SETTEXT,0,(LPARAM)L"Grace Hopper"); GetWindowTextW(button,tag,100);
    preview(testWindow,L"build\\booking.bgra");
    /* Enter reaches the Default button, which asks for a seat. */
    PostMessageW(testWindow,WM_COMMAND,IDOK,0);
    HWND box=wait_dialog(NULL); if(!box) { end_fixture(); return 274; }
    preview(box,L"build\\bookbox.bgra"); PostMessageW(box,WM_COMMAND,IDCANCEL,0); Sleep(200);
    PostMessageW(testWindow,WM_COMMAND,IDCANCEL,0);
    if(WaitForSingleObject(child,5000)!=WAIT_OBJECT_0) { end_fixture(); return 275; }
    return ok?0:276;
}
/* Run the message loop until the analysis of the code on screen is done. */
static int settle(void) {
    ULONGLONG end=GetTickCount64()+40000; MSG m; problemPage=-1;
    if(!analysisThread) semantic_query(VC_IDLE);
    while(GetTickCount64()<end && (analysisThread || problemPage!=active)) {
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        Sleep(5);
    }
    return problemPage==active;
}
static void type_code(PCWSTR s) { SetWindowTextW(app->source,s); SendMessageW(app->source,EM_SETSEL,0,0); editor_text(); }
static int row_named(HWND list,PCWSTR name) { return (int)SendMessageW(list,CB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)name); }
static int navigation_test(void) {
    SetWindowPos(frame,NULL,20,20,dip(1400),dip(940),SWP_NOZORDER);
    dirty=0; new_click(app); add(1,16,16,NULL); wcscpy(doc.controls[0].name,L"go"); add(3,16,80,NULL); wcscpy(doc.controls[1].name,L"who");
    switch_view(1); refresh_navigation();
    if(SendMessageW(navObject,CB_GETCOUNT,0,0)!=4 || row_named(navObject,L"Form")!=1 || row_named(navObject,L"who")!=3) return 281;
    /* Choosing an event without code writes it. */
    SendMessageW(navObject,CB_SETCURSEL,(WPARAM)row_named(navObject,L"who"),0); choose_navigation(0);
    int focus=row_named(navEvent,L"Focus"); if(focus<0) return 282;
    SendMessageW(navEvent,CB_SETCURSEL,(WPARAM)focus,0); choose_navigation(1); editor_text();
    if(wcscmp(doc.controls[1].focus,L"who_focus") || !wcsstr(codeText,L"void who_focus(Main *form)")) { _putws(doc.controls[1].focus); _putws(codeText); return 283; }
    refresh_navigation();
    if(navChosen!=1 || SendMessageW(navEvent,CB_GETCURSEL,0,0)!=row_named(navEvent,L"Focus")) return 284;
    SendMessageW(navObject,CB_SETCURSEL,1,0); choose_navigation(0);
    SendMessageW(navEvent,CB_SETCURSEL,(WPARAM)row_named(navEvent,L"Load"),0); choose_navigation(1);
    if(wcscmp(doc.load,L"form_load")) return 285;
    /* The lists follow the caret, and a second choice never writes twice. */
    int count=functionCount, at=functions[function_named(L"who_focus")].open+1;
    SendMessageW(app->source,EM_SETSEL,at,at); refresh_navigation(); if(navChosen!=1) return 286;
    SendMessageW(navObject,CB_SETCURSEL,1,0); choose_navigation(0); refresh_navigation();
    if(navChosen!=NAV_FORM || functionCount!=max(count,2)) return 287;
    SendMessageW(navObject,CB_SETCURSEL,0,0); choose_navigation(0); refresh_navigation();
    if(caret() || navCount!=3) return 288;
    return 0;
}
static int problem_test(void) {
    wchar_t words[140];
    dirty=0; new_click(app); switch_view(1);
    type_code(L"#include \"Main.ui.h\"\r\n/* \xE9\x4E2D */ int one(void) { int valeu = 1; return value; }\r\nint two(void) {\r\n    int a = 2\r\n    return a;\r\n}\r\nvoid hi(void) { MsgBox(L\"Hi\"); }\r\n");
    if(!settle()) return 291;
    if(problemCount!=3) { swprintf_s(words,140,L"%d problems",problemCount); _putws(words); for(int i=0;i<problemCount;i++) _putws(problems[i].text); return 292; }
    showlog=1; list_problems(); arrange(); SendMessageW(output,EM_SETSEL,0,0); refresh_navigation(); preview(frame,L"build\\problems.bgra"); showlog=0; arrange();
    /* The mark covers the misspelled word, behind characters of several bytes. */
    Problem p=problems[0]; editor_text();
    if(wcsncmp(codeText+p.start,L"value;",6) || p.end-p.start!=5 || !p.fixable || wcscmp(p.fix,L"valeu")) { swprintf_s(words,140,L"%d-%d fix %d %.50s at %.20s",p.start,p.end,p.fixable,p.fix,codeText+p.start); _putws(words); return 293; }
    int line; go_problem(1); line=problems[1].line; if(line!=4 || !explain(problems[1].text)) return 294;
    /* Typing in front moves the marks along. */
    SendMessageW(app->source,EM_SETSEL,0,0); SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L"/**/\r");
    if(problemCount!=3 || problems[0].start!=p.start+5) return 295;
    /* Each repair removes one mistake. */
    for(int left=3;left;left--) {
        if(!settle() || problemCount!=left) { swprintf_s(words,140,L"%d left of %d",problemCount,left); _putws(words); return 296; }
        go_problem(0); if(!fix_words(problems,words,140)) { _putws(problems[0].text); return 297; }
        fix_problem();
    }
    if(!settle() || problemCount) return 298;
    editor_text(); return wcsstr(codeText,L"#include \"vc.h\"") && wcsstr(codeText,L"int a = 2;") && wcsstr(codeText,L"return valeu;")?0:299;
}
static int options_test(void) {
    Options kept=options,bad=defaults; int result=0;
    bad.editorSize=900; bad.scheme=99; clean_options(&bad);
    if(bad.editorSize!=defaults.editorSize || bad.scheme) return 301;
    options=defaults; options.scheme=3; options.wrap=1; options.lineNumbers=0; options.editorSize=20; wcscpy(options.face,L"Courier New"); apply_options();
    type_code(L"int a;\r\n/* A long line that has to continue in the next row because the window is not wide enough for all of its words, which is the purpose of this test of wrapping, so here are some more words to fill it */\r\nint b;\r\n");
    DWORD c=schemes[2].colors[CODE_KEYWORD]; highlight();
    CHARFORMAT2W f={0}; f.cbSize=sizeof f; SendMessageW(app->source,EM_SETSEL,0,3); SendMessageW(app->source,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
    if(f.crTextColor!=RGB(c>>16&255,c>>8&255,c&255) || wcscmp(f.szFaceName,L"Courier New")) result=302;
    else if(SendMessageW(app->source,EM_GETLINECOUNT,0,0)<5) result=303;
    else { goto_line(3); if(wcsncmp(codeText+caret(),L"int b;",6)) result=304; }
    preview(frame,L"build\\scheme.bgra");
    /* Code has the colors of the scheme before the highlighter gets to it. */
    for(int pass=0;pass<2 && !result;pass++) {
        if(!pass) {
            static wchar_t longer[60000]; *longer=0;
            for(int i=0;i<1500;i++) wcscat_s(longer,60000,L"int a; /* note */\r\n");
            wcscpy(source[0],longer); editorStale[0]=1; loading++; sync_editor(0); loading--;
        } else { options.scheme=5; apply_options(); }
        for(int at=0;at<2 && !result;at++) {
            int pos=at?18*1400+5:5; /* A semicolon. */ if(pass && !at) continue;
            SendMessageW(app->source,EM_SETSEL,pos,pos+1); SendMessageW(app->source,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
            if(f.crTextColor!=code[CODE_TEXT] || f.crBackColor!=code[CODE_BACK] || f.dwEffects&CFE_AUTOCOLOR) result=305+pass;
        }
    }
    options=kept; apply_options(); return result;
}
static int browser_test(void) {
    /* F1 opens a page that forwards to the topic in docs\\help.html. */
    wchar_t file[MAX_PATH]; static wchar_t page[2000];
    if(!help_link(L"controls/button",file) || !read_file(file,page) || !wcsstr(page,L"/docs/help.html#controls/button")) return 312;
    /* Every function of vc.h can be inserted as a call. */
    dirty=0; new_click(app); switch_view(1); type_code(L"#include \"Main.ui.h\"\r\nvoid f(void) {\r\n\r\n}\r\n");
    int at=(int)(wcschr(codeText,'{')-codeText)+2; SendMessageW(app->source,EM_SETSEL,at,at);
    insert_function(function_help(L"MsgBox")); editor_text();
    return wcsstr(codeText,L"#include \"vc.h\"") && wcsstr(codeText,L"{\rMsgBox(text)")?0:311;
}
/* query, text, replacement, result. A - stands for no case and W for words. */
static int match_test(void) {
    static const struct { int sensitive,word,regex; PCWSTR query,text,with,result; } all[]={
        {0,0,0,L"cat",L"cat Cat concat",L"dog",L"dog dog condog"},{1,0,0,L"cat",L"cat Cat concat",L"dog",L"dog Cat condog"},
        {0,1,0,L"cat",L"cat Cat concat cat_1",L"dog",L"dog dog concat cat_1"},{0,0,0,L"a.b",L"a.b axb",L"$0",L"$0 axb"},
        {1,0,1,L"\\d+",L"a1 b22 333",L"<$0>",L"a<1> b<22> <333>"},{1,0,1,L"(\\w+) (\\w+)",L"one two",L"$2 $1",L"two one"},
        {1,0,1,L"^",L"a\rb",L"// ",L"// a\r// b"},{1,0,1,L"\\s+$",L"a  \rb \r",L"",L"a\rb"},{1,0,1,L"\"[^\"]*\"",L"x \"a b\" \"c\"",L"S",L"x S S"},
        {1,0,1,L"a{2,3}",L"a aa aaaa",L"_",L"a _ _a"},{1,0,1,L"<.+?>",L"<a><b>",L"_",L"__"},{1,0,1,L"<.+>",L"<a><b>",L"_",L"_"},
        {0,0,1,L"[a-c]x|Y",L"AX dx y",L"_",L"_ dx _"},{1,0,1,L"(a|ab)(c|bcd)",L"abcd",L"$1-$2",L"a-bcd"},{1,0,1,L"(a*)*b",L"aaab",L"_",L"_"},
        {1,0,1,L"[^a-z\\]]+",L"ab12]c",L"_",L"ab_]c"},{1,1,1,L"a|ab",L"ab a b",L"_",L"_ _ b"},{1,0,1,L"\\bint\\b",L"int print int",L"long",L"long print long"},
        {1,0,1,L"(x)?y",L"y",L"[$1]",L"[]"},{1,0,1,L"a\\nb",L"a\rb",L"a\\tb",L"a\tb"},{1,0,1,L"(?:ab){2}",L"ababab",L"_",L"_ab"},{1,0,1,L"a??b",L"aab",L"_",L"a_"}
    };
    static PCWSTR const wrong[]={L"(",L")",L"[a",L"*",L"a**",L"\\",L"a{3,2}",L"(?=a)",L"((((a{200}){200}){200}){200}){200}"};
    int old[]={findCase,findWord,findRegex},result=0; wchar_t out[200];
    for(size_t i=0;i<_countof(all) && !result;i++) {
        findCase=all[i].sensitive; findWord=all[i].word; findRegex=all[i].regex;
        if(match_prepare(all[i].query) || match_replace_all(all[i].text,(int)wcslen(all[i].text),all[i].with,out,200)<1 || wcscmp(out,all[i].result)) { wprintf(L"%s gives %s\n",all[i].query,out); result=321; }
    }
    findCase=findRegex=1; findWord=0;
    for(size_t i=0;i<_countof(wrong) && !result;i++) if(!match_prepare(wrong[i])) { _putws(wrong[i]); result=322; }
    /* Expressions that explode must end, and long texts must not. */
    static wchar_t text[CAP]; for(int i=0;i<200000;i++) text[i]='a';
    ULONGLONG began=GetTickCount64();
    if(!result && (match_prepare(L"(a+)+b") || match_next(text,200000,0)!=-1)) result=323;
    if(!result && (match_prepare(L"a.*a") || match_next(text,200000,0)!=1 || mark[1]!=200000)) result=324;
    if(!result && (match_prepare(L"zz+|b") || match_next(text,200000,0))) result=325;
    if(!result && GetTickCount64()-began>5000) result=326;
    findCase=old[0]; findWord=old[1]; findRegex=old[2]; return result;
}
static int search_test(void) {
    dirty=0; new_click(app); wcscpy(source[0],L"int alpha;\r\nint beta;\r\n"); add_form(); wcscpy(source[0],L"/* alpha */\r\n");
    if(!add_extra(L"helper.c")) return 331;
    type_code(L"int x;\r\nlong alpha = 2;\r\n"); if(!store_page()) return 331;
    wcscpy(searchFor,L"alpha"); wcscpy(searchWith,L"gamma"); findCase=findWord=findRegex=0; searchFile=-1;
    HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(112),frame,search_dialog); if(!w) return 332;
    preview(w,L"build\\replace.bgra");
    int rows=(int)SendDlgItemMessageW(w,677,LB_GETCOUNT,0,0); if(hitCount!=3 || hitFiles!=3 || rows!=6) { wprintf(L"%d matches, %d files, %d rows\n",hitCount,hitFiles,rows); return 333; }
    int count; if(replace_files(L"alpha",L"gamma",&count) || count!=3) return 334;
    if(!wcsstr(pages[0].code[0],L"int gamma;\r\nint beta;") || !wcsstr(source[0],L"gamma") || !wcsstr(extras[0].text,L"long gamma = 2;\r\n")) return 335;
    editor_text(); if(!wcsstr(codeText,L"long gamma")) return 336;
    search_show(w); if(hitCount || !IsWindowEnabled(GetDlgItem(w,680))) return 337;
    if(!undo_replace() || !wcsstr(pages[0].code[0],L"int alpha;") || !wcsstr(extras[0].text,L"long alpha")) return 338;
    search_show(w); DestroyWindow(w); if(hitCount!=3) return 339;
    go_hit(hits[0]); CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    if(active || view!=1 || r.cpMin!=4 || r.cpMax!=9) return 340;
    keep_list(); if(!open_hit_row(2) || view!=3 || breakpoint_row()!=2) return 341;
    quick_find(); SetWindowTextW(findBox,L"x|alpha"); findRegex=1; SendMessageW(app->source,EM_SETSEL,0,0);
    preview(frame,L"build\\search.bgra"); find_next(0); find_next(0); SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r);
    findRegex=0; close_find(); return r.cpMin==12 && r.cpMax==17?0:342;
}
/* Draw a list or tip over the picture of the window below it. */
static void overlay(HWND w,HWND popup,PCWSTR name) {
    wchar_t part[80]; int size[2][2]; DWORD *data[2]={0}; POINT at={0,0}; RECT r;
    swprintf_s(part,80,L"%s.part",name); preview(w,name); preview(popup,part);
    PCWSTR files[2]={name,part};
    for(int i=0;i<2;i++) { FILE *f=_wfopen(files[i],L"rb"); if(!f) return; fread(size[i],4,2,f); data[i]=calloc((size_t)size[i][0]*size[i][1],4); if(data[i]) fread(data[i],4,(size_t)size[i][0]*size[i][1],f); fclose(f); }
    GetClientRect(popup,&r); MapWindowPoints(popup,w,(POINT *)&r,2); at.x=r.left; at.y=r.top;
    if(data[0] && data[1]) {
        for(int y=-1;y<=size[1][1];y++) for(int x=-1;x<=size[1][0];x++) {
            int tx=at.x+x,ty=at.y+y,edge=x<0 || y<0 || x==size[1][0] || y==size[1][1];
            if(tx>=0 && ty>=0 && tx<size[0][0] && ty<size[0][1]) data[0][ty*size[0][0]+tx]=edge?0x808890:data[1][y*size[1][0]+x];
        }
        FILE *f=_wfopen(name,L"wb"); if(f) { fwrite(size[0],4,2,f); fwrite(data[0],4,(size_t)size[0][0]*size[0][1],f); fclose(f); }
    }
    free(data[0]); free(data[1]); DeleteFileW(part);
}
/* One running window with every visible control, cut into single pictures. */
typedef struct { int kind,x,y,w,h; PCWSTR text; } Sample;
static const Sample classics[]={{0,24,24,136,40,L"Press me"},{1,200,24,176,40,L"A short text"},{2,416,24,200,32,L"Type here"},{3,656,24,176,32,L"Send me news"},
        {4,24,96,136,28,L"Small"},{4,24,128,136,28,L"Large"},{5,200,96,176,32,L"Coffee|Tea|Water"},{6,416,96,200,112,L"Monday|Tuesday|Wednesday|Thursday|Friday"},{7,656,96,232,112,L"Several lines of text"},
        {8,24,240,176,112,L"Delivery"},{9,240,240,136,112,L"assets\\VisualC.png"},{10,416,240,112,112,L"assets\\VisualC.png"},{11,568,240,200,22,L"40"},{12,808,240,22,136,L"30"},
        {14,568,296,200,32,L""},{15,24,392,240,120,L"."},{16,304,392,240,120,L"*.c"},{17,584,392,136,96,L"Rounded"},{18,752,392,136,96,L""},{19,24,544,240,36,L"First|Second|Third"},{20,304,544,416,72,L""}};
static const Sample modern[]={{KT_TABS,24,24,280,136,L"General|Details|History"},{KT_PROGRESS,336,24,240,22,L"64"},{KT_SLIDER,336,72,240,32,L"40"},{KT_NUMBER,336,128,120,32,L"12"},{KT_DATE,608,24,168,32,L"2027-03-15"},{KT_LINK,608,80,176,28,L"Read the manual"},
        {KT_CALENDAR,24,184,264,232,L"2027-03-15"},{KT_LIST,312,184,296,160,L"Ann;31|Ben;28|Chloe;45|David;39"},{KT_TREE,632,184,256,160,L"Fruit|>Apple|>Pear|Vegetables|>Carrot"},{KT_RICH,312,360,576,56,L"Formatted text with bold words and colors"},{KT_STATUS,0,434,912,30,L"Ready|Line 1|UTF-8"}};
static void show_gallery(const Sample *items,int count,int height,int theme,PCWSTR picture,PCWSTR mapMode) {
    dirty=0; new_click(app); doc.width=912; doc.height=height; wcscpy(doc.title,L"Every control");
    for(size_t i=0;i<(size_t)count;i++) {
        add(items[i].kind,items[i].x,items[i].y,NULL); Widget *a=doc.controls+doc.count-1;
        a->x=items[i].x; a->y=items[i].y; a->w=items[i].w; a->h=items[i].h; wcscpy(a->text,items[i].text);
        if(items[i].kind==5 || items[i].kind==6) a->pick=i==6?1:3;
        if(items[i].kind==9 || items[i].kind==10) a->fit=1;
        if(items[i].kind==KT_PROGRESS || items[i].kind==KT_SLIDER || items[i].kind==KT_TREE) a->style|=262144;
        if(items[i].kind==KT_LIST) a->pick=2;
    }
    settings.theme=theme;
    if(*mapMode && height<500) preview(canvas,L"build\\gallery-design.bgra");
    if(!launch_fixture()) return;
    Sleep(300); preview(testWindow,picture);
    FILE *f=*mapMode?_wfopen(L"build\\gallery.map",mapMode):NULL; RECT r;
    for(size_t i=0;f && i<(size_t)count;i++) {
        GetWindowRect(GetDlgItem(testWindow,100+(int)i),&r); MapWindowPoints(NULL,testWindow,(POINT *)&r,2);
        fprintf(f,"%ls%s %ld %ld %ld %ld\n",tools[items[i].kind].type,height<500?"@2":"",r.left,r.top,r.right,r.bottom);
    }
    if(f) fclose(f);
    end_fixture();
}
static void gallery(void) {
    show_gallery(classics,_countof(classics),640,2,L"build\\gallery.bgra",L"w");
    show_gallery(modern,_countof(modern),464,1,L"build\\gallery-light.bgra",L"");
    show_gallery(modern,_countof(modern),464,2,L"build\\gallery2.bgra",L"a");
}
static void editor_previews(void) {
    wchar_t base[MAX_PATH]; GetFullPathNameW(L"Examples\\Booking.visualc",MAX_PATH,base,NULL);
    dirty=0; load_project(base); SetWindowPos(frame,NULL,20,20,dip(1240),dip(780),SWP_NOZORDER); switch_view(1); refresh_navigation();
    SendMessageW(navObject,CB_SETCURSEL,(WPARAM)row_named(navObject,L"name"),0); choose_navigation(0); refresh_navigation();
    COMBOBOXINFO c={sizeof c}; SendMessageW(navEvent,CB_SHOWDROPDOWN,TRUE,0); GetComboBoxInfo(navEvent,&c);
    overlay(frame,c.hwndList,L"build\\events.bgra"); SendMessageW(navEvent,CB_SHOWDROPDOWN,FALSE,0);
    /* A mistake with its explanation. */
    editor_text(); wchar_t *at=wcsstr(codeText,L"show_price(form);\r}"); int pos=at?(int)(at-codeText)+16:0;
    SendMessageW(app->source,EM_SETSEL,pos,pos+1); SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L""); settle(); go_problem(0);
    static wchar_t text[700]; POINT p={0}; if(problemCount) problem_words(problems,text,700);
    SendMessageW(app->source,EM_POSFROMCHAR,(WPARAM)&p,problems[0].start); ClientToScreen(app->source,&p);
    hide_tip(); tipOwner=app->source; tipText=text; place_tip(p); overlay(frame,tipWindow,L"build\\quickfix.bgra"); hide_tip();
    fix_problem(); settle();
    /* Suggestions with a description in the status line. */
    editor_text(); at=wcsstr(codeText,L"    show_price(form);\r}"); pos=at?(int)(at-codeText):0;
    SendMessageW(app->source,EM_SETSEL,pos,pos); SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L"    Str\r"); SendMessageW(app->source,EM_SETSEL,pos+7,pos+7); SetFocus(app->source); complete(1);
    MSG m; ULONGLONG end=GetTickCount64()+15000; while(GetTickCount64()<end && (analysisThread || GetTickCount64()+13500<end)) { while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } Sleep(5); }
    preview(frame,L"build\\suggest.bgra"); ShowWindow(completion,SW_HIDE); dirty=0;
}
static void dialog_previews(void) {
    static const struct { int id; DLGPROC proc; PCWSTR file; } all[]={{106,control_dialog,L"build\\dlg-control.bgra"},
        {107,form_dialog,L"build\\dlg-form.bgra"},{108,menus_dialog,L"build\\dlg-menu.bgra"},{110,file_dialog,L"build\\dlg-file.bgra"},{111,functions_dialog,L"build\\functions.bgra"}};
    dirty=0; new_click(app); add(2,24,24,NULL);
    for(size_t i=0;i<_countof(all);i++) {
        HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(all[i].id),frame,all[i].proc);
        if(w) { preview(w,all[i].file); DestroyWindow(w); }
    }
}
int feature_test(void) {
    set_theme(app,2); ShowWindow(frame,SW_SHOWNORMAL);
    if(_wgetenv(L"VISUALC_DOCS")) { dialog_previews(); gallery(); editor_previews(); }
    int (*const all[])(void)={menu_test,tab_test,sheet_test,navigation_test,problem_test,safety_test,checked_test,lesson_test,options_test,browser_test,match_test,search_test,widget_test,kind_test,function_test,booking_test};
    for(size_t i=0;i<_countof(all);i++) { int r=all[i](); if(r) { wprintf(L"Feature test stopped at %d.\n",r); return r; } }
    return 0;
}
