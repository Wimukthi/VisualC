/* The code window: random edits against a plain copy of the text, folding,
   selection, search, and the time it takes with two million lines. */
static int code_sound(Code *c,const wchar_t *plain_,int n) {
    if(c->size!=n || wmemcmp(whole_text(c),plain_,(size_t)n)) return 1;
    int l=0,in=0; if(begin_of(c,0)) return 2;
    for(int i=0;i<n;i++) if(plain_[i]=='\r' && begin_of(c,++l)!=i+1) return 3;
    if(l+1!=c->lines) return 4;
    follow_comments(c,c->lines-1);
    for(int i=0;i<c->lines;i++) { if(*inside_of(c,i)!=in) return 5; in=comment_after(c,i,in); }
    int shown=0; for(int i=0;i<c->lines;i++) if(!is_hidden(c,i)) { if(shown_index(c,i)!=shown || line_shown(c,shown)!=i) return 6; shown++; }
    return shown==lines_shown(c)?0:7;
}
static double lapse(LARGE_INTEGER *from) { LARGE_INTEGER now,f; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&f); double ms=(double)(now.QuadPart-from->QuadPart)*1000/(double)f.QuadPart; *from=now; return ms; }
static int slow(PCWSTR what,double ms,double limit) { wprintf(L"%-52s %9.2f ms%s\n",what,ms,ms>limit?L"   TOO SLOW":L""); return ms>limit; }
static int big_test(int lines) {
    static const wchar_t block[]=L"int value_%07d(int a, int b) {\r\n    /* Adds two numbers. */\r\n    const char *text = \"brace } in a string\";\r\n    if(a > b) {\r\n        return a + b * 2; // done\r\n    }\r\n    return 0;\r\n}\r\n";
    int groups=lines/8,late=0; wchar_t *all=malloc((size_t)groups*200*sizeof *all),*o=all; if(!all) return 590;
    for(int i=0;i<groups;i++) o+=swprintf(o,200,block,i);
    LARGE_INTEGER t; lapse(&t); Code *c=shown_code();
    dirty=0; new_click(app); switch_view(1); c=shown_code(); loading++; set_source_text(0,all); editorStale[0]=1; free(all); lapse(&t); sync_editor(0); loading--; UpdateWindow(c->w);
    wprintf(L"%d lines, %.1f million characters\n",c->lines,c->size/1e6); late|=slow(L"Open and show",lapse(&t),900);
    int middle=begin_of(c,c->lines/2)+4; SendMessageW(c->w,EM_SETSEL,(WPARAM)middle,middle); SendMessageW(c->w,EM_SCROLLCARET,0,0); UpdateWindow(c->w); late|=slow(L"Jump to the middle",lapse(&t),300);
    SendMessageW(c->w,WM_KEYDOWN,VK_RIGHT,0); UpdateWindow(c->w); lapse(&t);
    SendMessageW(c->w,WM_CHAR,'x',0); UpdateWindow(c->w); late|=slow(L"First key there",lapse(&t),60);
    double worst=0,sum=0; int painted=codePaints; for(int i=0;i<200;i++) { SendMessageW(c->w,WM_CHAR,i%9==8?' ':'a'+i%26,0); UpdateWindow(c->w); double ms=lapse(&t); sum+=ms; worst=max(worst,ms); }
    if(codePaints-painted<200) { _putws(L"Nothing was painted"); return 593; }
    late|=slow(L"Typing, average key",sum/200,8); late|=slow(L"Typing, slowest key",worst,40);
    for(int i=0;i<50;i++) { SendMessageW(c->w,EM_REPLACESEL,TRUE,(LPARAM)L"\r"); UpdateWindow(c->w); } late|=slow(L"New line, average",lapse(&t)/50,10);
    for(int i=0;i<200;i++) { scroll_rows_by(c,3); UpdateWindow(c->w); } late|=slow(L"Scrolling three lines, average",lapse(&t)/200,10);
    for(int i=0;i<100;i++) { scroll_rows_by(c,(i*7919)%c->lines*(i&1?1:-1)); UpdateWindow(c->w); } late|=slow(L"Dragging the scroll bar, average",lapse(&t)/100,12);
    SendMessageW(c->w,EM_SETSEL,0,0); SendMessageW(c->w,EM_SCROLLCARET,0,0); UpdateWindow(c->w); SendMessageW(c->w,EM_REPLACESEL,TRUE,(LPARAM)L"/*"); UpdateWindow(c->w); late|=slow(L"Open a comment in the first line",lapse(&t),60);
    SendMessageW(c->w,EM_SETSEL,(WPARAM)c->size,c->size); SendMessageW(c->w,EM_SCROLLCARET,0,0); UpdateWindow(c->w); late|=slow(L"Jump to the end",lapse(&t),700);
    SendMessageW(c->w,EM_UNDO,0,0); UpdateWindow(c->w); late|=slow(L"Undo at the other end",lapse(&t),100);
    int turns=0; double turn=0; lapse(&t); while(turns<5000) { double ms; int done=scan_functions(6); ms=lapse(&t); turn=max(turn,ms); turns++; if(done) break; } wprintf(L"%d functions in %d turns\n",functionCount,turns); late|=slow(L"List of functions, longest turn",turn,25);
    refresh_navigation(); lapse(&t); refresh_navigation(); late|=slow(L"Lists above the code",lapse(&t),30);
    SetWindowTextW(findBox,L"value_0000001"); SendMessageW(c->w,EM_SETSEL,0,0); lapse(&t); find_next(0); find_next(0); late|=slow(L"Find, through the whole file",lapse(&t),1500);
    find_next(1); late|=slow(L"Find backwards",lapse(&t),1500);
    SendMessageW(c->w,EM_SETSEL,0,0); lapse(&t); outline_action(1,0); UpdateWindow(c->w); late|=slow(L"Fold every function",lapse(&t),1500);
    SendMessageW(c->w,WM_CHAR,' ',0); UpdateWindow(c->w); late|=slow(L"Type with every function folded",lapse(&t),60);
    outline_action(-1,0); lapse(&t); int had=c->size; SetWindowTextW(findBox,L"Adds"); SetWindowTextW(replaceBox,L"Counts"); replace_all(); UpdateWindow(c->w); late|=slow(L"Replace all",lapse(&t),3000);
    if(c->size!=had+2*groups) { wprintf(L"%d more\n",c->size-had); return 591; }
    SendMessageW(c->w,EM_UNDO,0,0); UpdateWindow(c->w); late|=slow(L"Undo of all",lapse(&t),1500);
    if(c->size!=had) return 592;
    capture_source(); late|=slow(L"Copy for saving",lapse(&t),900);
    Analysis *a=analysis_input(VC_IDLE,0,0); late|=slow(L"Copy for the checks",lapse(&t),150); free_analysis(a);
    if(lines<200000) { a=analysis_input(VC_IDLE,0,0); lapse(&t); int ok=run_analysis(a); wprintf(L"%d mistakes, %d, in the background\n",a->result.problemCount,ok); slow(L"Check of the whole file, in the background",lapse(&t),1e9); free_analysis(a); }
    KillTimer(frame,47); KillTimer(frame,45); dirty=0; new_click(app);
    return late?599:0;
}
int code_test(void) {
    set_theme(app,2); ShowWindow(frame,SW_SHOWNORMAL); options.diagnostics=options.completion=0; dirty=0; new_click(app); switch_view(1);
    Code *c=shown_code(); SetFocus(c->w); static wchar_t model[300000]; int n=0; unsigned seed=7;
#define RANDOM(k) ((int)((seed=seed*1103515245u+12345u)>>8)%(k))
    static const wchar_t *parts[]={L"/*",L"*/",L"\r",L"\r\r",L"{\r",L"}\r",L"\"",L"//",L"x",L"word ",L"\\",L"\t",L"int a;\r",L"'",L"é漢字",L"{",L"}",L"void f(void) {\r    a();\r}\r"};
    fill_text(c,L"");
    for(int i=0;i<19000;i++) {
        int k=RANDOM(100),at=RANDOM(n+1),want=RANDOM(k<97?12:300),gone=k<60?0:min(want,n-at); PCWSTR put=parts[RANDOM(_countof(parts))]; int m=k<75?(int)wcslen(put):0;
        if(n+m>290000) m=0;
        if(k==99 && i%3==0) { outline_action(1,0); }
        else if(k==98) outline_action(0,at);
        else {
            SendMessageW(c->w,EM_SETSEL,(WPARAM)at,at+gone); replace_text(c,at,at+gone,put,m,0);
            memmove(model+at+m,model+at+gone,(size_t)(n-at-gone)*sizeof *model); wmemcpy(model+at,put,(size_t)m); n+=m-gone;
        }
        int bad=i%97?0:code_sound(c,model,n); if(i%7==0) { lay_rows(c); paint_code(c,ruler,(RECT){0,0,300,300}); }
        if(bad) { wprintf(L"Edit %d: %d\n",i,bad); return 570; }
    }
    /* Everything back, everything again. */
    while(take_back(c,0)) {} if(c->size || c->lines!=1 || code_sound(c,model,0)) return 571;
    while(take_back(c,1)) {} if(code_sound(c,model,n)) return 572;
    /* Words typed in a row are one step each. */
    fill_text(c,L""); for(PCWSTR s=L"int first = 12;";*s;s++) SendMessageW(c->w,WM_CHAR,*s,0);
    if(c->changes<3 || c->changes>8) { wprintf(L"%d steps\n",c->changes); return 573; }
    take_back(c,0); if(c->size>=15 || c->size<10) return 574;
    /* Keys, words, lines and dragging. */
    fill_text(c,L"int alpha = 1;\r\n\tint beta;\r\n\r\nlast"); SendMessageW(c->w,WM_KEYDOWN,VK_END,0); if(c->caret!=14) return 575;
    SendMessageW(c->w,WM_KEYDOWN,VK_DOWN,0); if(row_of(c,c->caret)!=1 || c->caret!=end_of(c,1)) return 576;
    SendMessageW(c->w,WM_KEYDOWN,VK_HOME,0); if(c->caret!=16) return 577; SendMessageW(c->w,WM_KEYDOWN,VK_HOME,0); if(c->caret!=15) return 578;
    SendMessageW(c->w,WM_KEYDOWN,VK_BACK,0); if(c->lines!=3) return 579; SendMessageW(c->w,EM_UNDO,0,0); if(c->lines!=4) return 580;
    POINT p=place_of(c,6); SendMessageW(c->w,WM_LBUTTONDBLCLK,MK_LBUTTON,MAKELPARAM(p.x+2,p.y+4)); SendMessageW(c->w,WM_LBUTTONUP,0,MAKELPARAM(p.x+2,p.y+4)); if(select_from(c)!=4 || select_to(c)!=9) return 581;
    /* The selected word moves to the last line. */
    clicks=0; POINT end=place_of(c,c->size); SendMessageW(c->w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(p.x+2,p.y+4)); SendMessageW(c->w,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(end.x,end.y+4)); SendMessageW(c->w,WM_LBUTTONUP,0,MAKELPARAM(end.x,end.y+4));
    if(wcscmp(whole_text(c),L"int  = 1;\r\tint beta;\r\rlastalpha")) { _putws(whole_text(c)); return 582; }
    SendMessageW(c->w,EM_UNDO,0,0); if(wcscmp(whole_text(c),L"int alpha = 1;\r\tint beta;\r\rlast")) return 583;
    /* Emoji, accents and scripts whose letters join stay whole. */
    fill_text(c,L"a\xD83D\xDE00" L"b e\x0301 සිංහල /* x */"); c->caret=c->anchor=1; if(step_over(c,1,1)!=3 || step_over(c,3,-1)!=1 || step_over(c,5,1)!=7) return 584;
    fill_text(c,L"/* සිංහල, தமிழ், عربى and 漢字 */\r\nvoid greet_click(Main *form)\r\n{\r\n\tMsgBox(L\"Hello, wörld \xD83D\xDE00\");\r\n\tif(1) {\r\n\t\tputs(\"folded\");\r\n\t}\r\n}\r\n"); outline_action(0,begin_of(c,4)); SendMessageW(c->w,EM_SETSEL,55,70); preview(frame,L"build\\code.bgra");
    options.wrap=1; fill_text(c,L"/* A long line that continues in the next row because the window is not wide enough for all of its words, which is the purpose of this test, so here are some more words to fill it up to the end and over */\r\nint a;\r\n"); SendMessageW(c->w,WM_SIZE,0,0); lay_rows(c);
    if(rowCount<4 || rows[1].line || rows[1].from<=rows[0].from || rows[0].to!=rows[1].from) return 585;
    SendMessageW(c->w,EM_SETSEL,0,0); SendMessageW(c->w,WM_KEYDOWN,VK_DOWN,0); if(c->caret!=rows[1].from) return 586;
    options.wrap=0; SendMessageW(c->w,WM_SIZE,0,0);
    int result=big_test(20000); if(!result) result=big_test(2000000); return result;
}
