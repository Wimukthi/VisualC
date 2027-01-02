/* Every step of every lesson: not solved at first, solved by Show me,
   without errors, and the finished programs run. */
static int lesson_test(void) {
    wchar_t text[500]; if(!load_lessons() || lessonCount<9) return 420;
    dirty=0; if(!open_lesson(0)) return 421;
    DWORD kept=0,size=sizeof kept; LSTATUS had=RegGetValueW(HKEY_CURRENT_USER,L"Software\\VisualC\\Options",L"lessons",RRF_RT_REG_DWORD,NULL,&kept,&size);
    if(!CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(114),frame,lesson_dialog)) return 422;
    int result=0;
    for(int i=0;i<lessonCount && !result;i++) {
        dirty=0; if(!open_lesson(i)) { result=423; break; }
        name_lessons(); show_step(); if(lessons[i].count<3 || !lessons[i].text) { result=424; break; }
        for(stepAt=0;stepAt<lessons[i].count && !result;stepAt++) {
            show_step(); LessonStep *s=lessons[i].steps+stepAt; wprintf(L"Lesson %d, step %d\n",i+1,stepAt+1);
            if(!s->text || !s->hint || step_solved(s)) { result=425; break; }
            if(s->run) lessonRan=1;
            else {
                check_step(); if(stepDone) { result=426; break; }
                if(!show_solution() || !step_solved(s)) { editor_text(); _putws(codeText); result=427; break; }
            }
            if(!settle_safety()) result=tell_all(428);
            /* Snow and Bars begin with a mistake on purpose. */
            for(int j=0;j<problemCount && !result;j++) if(problems[j].error || (stepAt+1==lessons[i].count)) result=tell_all(429);
            if(i==0 && stepAt==2) { SetWindowPos(lessonWindow,HWND_TOP,0,0,0,0,SWP_NOSIZE|SWP_SHOWWINDOW); check_step(); preview(lessonWindow,L"build\\lesson.bgra"); GetDlgItemTextW(lessonWindow,IDOK,text,500); if(wcscmp(text,L"Next step")) result=430; ShowWindow(lessonWindow,SW_HIDE); stepDone=0; }
        }
        if(result) break;
        wchar_t picture[80]; swprintf_s(picture,80,L"build\\lesson-%s.bgra",lessons[i].file); _wcslwr(picture);
        if(!launch_fixture()) { static wchar_t log[6000]; GetWindowTextW(output,log,6000); _putws(log); result=431; break; }
        if(i==3 || i==8) SendMessageW(GetDlgItem(testWindow,i==3?101:103),BM_CLICK,0,0);
        if(i==6) Sleep(1200); else Sleep(500);
        preview(testWindow,picture); if(!running()) result=432; end_fixture(); if(watch_report(NULL,1)) result=433;
    }
    if(lessonWindow) DestroyWindow(lessonWindow);
    if(had==ERROR_SUCCESS) RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\VisualC\\Options",L"lessons",REG_DWORD,&kept,sizeof kept); else RegDeleteKeyValueW(HKEY_CURRENT_USER,L"Software\\VisualC\\Options",L"lessons");
    /* The project of a lesson never overwrites the original. */
    if(!result && *path) result=434;
    dirty=0; return result;
}
