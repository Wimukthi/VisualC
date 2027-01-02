/* The open menu follows the mouse and the arrow keys, and no light pixel
   is left around it in the dark theme. */
static int menuSteps,menuFault;
static int phase;
static PCWSTR menuPicture;
static VOID CALLBACK menu_driver(HWND w,UINT msg,UINT_PTR id,DWORD time) {
    (void)w; (void)msg; (void)id; (void)time; HWND open=FindWindowW(L"#32768",NULL);
    if(++menuSteps>60) { menuFault=442; wprintf(L"Menu step %d, open %d\n",phase,menuOpen); menuNext=-1; EndMenu(); return; }
    if(!open || !IsWindowVisible(open) || menuOpen<0) return;
    if(menuSteps<4) return;
    if(phase==0) {
        /* Look at the frame as it stands on the screen. */
        RECT r; GetWindowRect(open,&r); HDC dc=GetWindowDC(open); int bright=0;
        for(int x=0;x<r.right-r.left;x++) for(int y=0;y<4;y++) { COLORREF a=GetPixel(dc,x,y),b=GetPixel(dc,x,r.bottom-r.top-1-y); bright+=(a!=CLR_INVALID && (GetGValue(panel)<90 && GetGValue(a)>130))+(b!=CLR_INVALID && (GetGValue(panel)<90 && GetGValue(b)>130)); }
        ReleaseDC(open,dc); if(bright>8) { wprintf(L"%d light pixels\n",bright); menuFault=440; }
        HDC screen=GetDC(NULL); int wide=dip(700),high=dip(440); POINT o={0}; ClientToScreen(header,&o); BITMAPINFO info={0}; void *bits;
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),wide,-high,1,32,BI_RGB}; HBITMAP shot=CreateDIBSection(NULL,&info,DIB_RGB_COLORS,&bits,NULL,0); HDC mem=CreateCompatibleDC(NULL); HGDIOBJ old=SelectObject(mem,shot);
        BitBlt(mem,0,0,wide,high,screen,o.x,o.y,SRCCOPY); GdiFlush(); FILE *f=_wfopen(menuPicture,L"wb");
        if(f) { fwrite(&wide,4,1,f); fwrite(&high,4,1,f); fwrite(bits,4,(size_t)wide*high,f); fclose(f); }
        SelectObject(mem,old); DeleteDC(mem); DeleteObject(shot); ReleaseDC(NULL,screen);
        phase=1; POINT p={dip((menu_x(2)+menu_x(3))/2),dip(12)}; ClientToScreen(header,&p); SetCursorPos(p.x,p.y); PostMessageW(open,WM_MOUSEMOVE,0,MAKELPARAM(p.x,p.y)); return;
    }
    if(phase==1 && menuOpen==2) { phase=2; PostMessageW(header,WM_KEYDOWN,VK_RIGHT,0); return; }
    if(phase==2 && menuOpen==3) { phase=3; menuSteps=100; menuNext=-1; EndMenu(); }
}
static int menu_run(PCWSTR picture) {
    menuPicture=picture; phase=0; POINT kept; GetCursorPos(&kept); dirty=0; new_click(app); SetForegroundWindow(frame); menuSteps=menuFault=0;
    UINT_PTR clock=SetTimer(NULL,0,120,menu_driver); menu_open(0); KillTimer(NULL,clock); SetCursorPos(kept.x,kept.y);
    if(menuFault) return menuFault;
    return menuSteps>=100?0:441;
}
static int menu_test(void) {
    int result=menu_run(L"build\\menu.bgra"); if(result) return result;
    set_theme(app,1); UpdateWindow(frame); result=menu_run(L"build\\menu-light.bgra");
    if(!result && load_lessons() && CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(114),frame,lesson_dialog)) {
        name_lessons(); show_step(); ShowWindow(lessonWindow,SW_SHOW); preview(lessonWindow,L"build\\lesson-light.bgra"); DestroyWindow(lessonWindow);
    }
    HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(104),frame,about_dialog); if(w) { preview(w,L"build\\about-light.bgra"); DestroyWindow(w); }
    set_theme(app,2); return result;
}
