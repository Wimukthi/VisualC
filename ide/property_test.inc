/* The properties of windows and buttons, in a program that really runs. */
static int property_test(void) {
    wchar_t dir[160],base[MAX_PATH],file[MAX_PATH],text[300]; int ok=0;
    dirty=0; new_click(app); swprintf_s(dir,160,L"%s\\looks",jobdir); CreateDirectoryW(jobdir,NULL); CreateDirectoryW(dir,NULL);
    GetFullPathNameW(dir,MAX_PATH,base,NULL); wcscat(base,L"\\Looks.visualc");
    GetFullPathNameW(dir,MAX_PATH,file,NULL); wcscat(file,L"\\face.png"); if(!CopyFileW(L"assets\\VisualC.png",file,FALSE)) return 601;
    wcscpy(path,base); doc.width=420; doc.height=260; wcscpy(doc.title,L"Looks");
    add(0,20,20,NULL); Widget *a=current(); wcscpy(a->text,L"Save"); a->w=130; a->h=44; wcscpy(a->picture,L"face.png"); wcscpy(a->enter,L"button1_enter"); wcscpy(a->depart,L"button1_exit"); wcscpy(a->right,L"button1_right");
    add(1,20,80,NULL); a=current(); a->w=90; wcscpy(a->text,L"A label with more words than it has room for"); a->style|=2097152; a->align=1;
    add(1,130,80,NULL); a=current(); a->w=120; a->h=70; wcscpy(a->text,L"Several lines of text in one label"); a->style|=2048; a->align=1;
    add(6,270,20,NULL); a=current(); wcscpy(a->text,L"One|Two|Three"); a->line=40;
    add(0,20,180,NULL); a=current(); *a->text=0; a->w=60; a->h=44; wcscpy(a->picture,L"face.png");
    add(10,100,170,NULL); a=current(); wcscpy(a->text,L"face.png"); a->w=a->h=60; a->fit=1;
    int files=-1; for(int k=0;k<NT;k++) if(!wcscmp(tools[k].type,L"FileListBox")) files=k;
    add(files,270,150,NULL); a=current(); a->style|=1048576; a->h=90; /* Icons: No. */
    wcscpy(doc.icon,L"face.png"); doc.color=0x205080+1; doc.leastWidth=300; doc.leastHeight=200; doc.mostWidth=500; doc.mostHeight=300; doc.noclose=doc.notask=1;
    set_source_text(0,L"#include \"Main.ui.h\"\r\n#include \"vc.h\"\r\nvoid button1_enter(Main *form)\r\n{\r\n    ui_text(form->label1, L\"in\");\r\n}\r\nvoid button1_exit(Main *form)\r\n{\r\n    ui_text(form->label1, L\"out\");\r\n}\r\nvoid button1_right(Main *form)\r\n{\r\n    ui_text(form->label1, L\"right\");\r\n}\r\n"); editorStale[0]=1;
    if(!save_project(0)) return 602;
    dirty=0; load_project(base); if(doc.count!=7 || !(doc.controls[6].style&1048576) || wcscmp(doc.icon,L"face.png") || doc.mostWidth!=500 || doc.controls[3].line!=40 || wcscmp(doc.controls[0].right,L"button1_right")) return 603;
    /* The designer shows the picture, the window text color and the icon. */
    if(!shown_picture(L"face.png") || shown_picture(L"none.png")) return 604;
    select_item(-1); preview(frame,L"build\\looks.bgra"); sheetAt=0; select_item(0); preview(pane[PROPERTIES],L"build\\looks-sheet.bgra");
    if(!build_fixture(0) || !child) { GetWindowTextW(output,text,300); _putws(text); return 605; }
    WaitForInputIdle(child,10000); testWindow=NULL; EnumWindows(find_app,GetProcessId(child)); if(!testWindow) return 606;
    HWND button=GetDlgItem(testWindow,100); UINT scale=GetDpiForWindow(testWindow); RECT r,c;
#define EXPECT(code,test) if(!ok && !(test)) ok=code
    EXPECT(607,SendMessageW(testWindow,WM_GETICON,ICON_BIG,0) && SendMessageW(testWindow,WM_GETICON,ICON_SMALL,0));
    EXPECT(608,GetWindow(testWindow,GW_OWNER)!=NULL);
    EXPECT(609,GetMenuState(GetSystemMenu(testWindow,FALSE),SC_CLOSE,MF_BYCOMMAND)&MF_GRAYED);
    SetWindowPos(testWindow,NULL,0,0,3000,2000,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE); GetClientRect(testWindow,&c); EXPECT(610,abs(c.right-MulDiv(500,(int)scale,96))<3 && abs(c.bottom-MulDiv(300,(int)scale,96))<3);
    SetWindowPos(testWindow,NULL,0,0,50,50,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE); GetClientRect(testWindow,&c); EXPECT(611,abs(c.right-MulDiv(300,(int)scale,96))<3 && abs(c.bottom-MulDiv(200,(int)scale,96))<3);
    GetWindowRect(testWindow,&r); SetWindowPos(testWindow,NULL,0,0,r.right-r.left+MulDiv(120,(int)scale,96),r.bottom-r.top+MulDiv(60,(int)scale,96),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    SendMessageW(button,WM_MOUSEMOVE,0,MAKELPARAM(5,5)); EXPECT(612,fixture_text(101,L"in") || fixture_text(101,L"out")); /* Windows notices at once that the real mouse is elsewhere. */
    SendMessageW(button,WM_MOUSELEAVE,0,0); EXPECT(613,fixture_text(101,L"out"));
    SendMessageW(button,WM_CONTEXTMENU,(WPARAM)button,-1); EXPECT(614,fixture_text(101,L"right"));
    EXPECT(615,SendMessageW(GetDlgItem(testWindow,103),LB_GETITEMHEIGHT,0,0)==MulDiv(40,(int)scale,96));
    EXPECT(616,(GetWindowLongPtrW(GetDlgItem(testWindow,101),GWL_STYLE)&SS_ELLIPSISMASK)==SS_ENDELLIPSIS);
    if(_wgetenv(L"VISUALC_DOCS")) { SetWindowTextW(GetDlgItem(testWindow,101),L"A label with more words than it has room for"); Sleep(300); preview(testWindow,L"build\\looks-app.bgra"); }
    end_fixture();
    /* The program file carries every size of the icon. */
    swprintf_s(file,MAX_PATH,L"%s\\App.exe",jobdir); HMODULE exe=LoadLibraryExW(file,NULL,LOAD_LIBRARY_AS_DATAFILE);
    HRSRC group=exe?FindResourceW(exe,MAKEINTRESOURCEW(1),MAKEINTRESOURCEW(14)):NULL; EXPECT(617,group && SizeofResource(exe,group)==6+14*7); if(exe) FreeLibrary(exe);
    if(ok) return ok;
    /* No title bar, no icon. The empty part of the form moves the window. */
    doc.nobar=1; doc.noclose=0; *doc.icon=0; doc.leastWidth=doc.leastHeight=0; dirty=1;
    if(!build_fixture(0) || !child) return 618;
    WaitForInputIdle(child,10000); testWindow=NULL; EnumWindows(find_app,GetProcessId(child)); if(!testWindow) return 619;
    EXPECT(620,!(GetWindowLongPtrW(testWindow,GWL_STYLE)&WS_DLGFRAME)); GetWindowRect(testWindow,&r); GetClientRect(testWindow,&c);
    EXPECT(621,r.right-r.left==c.right && SendMessageW(testWindow,WM_NCHITTEST,0,MAKELPARAM(r.left+3,r.top+3))==HTCAPTION);
    EXPECT(622,!SendMessageW(testWindow,WM_GETICON,ICON_BIG,0));
    end_fixture(); dirty=0; return ok;
#undef EXPECT
}
