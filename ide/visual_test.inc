/* Only capture this project's test windows. A normal launch never writes previews. */
static void preview(HWND w,PCWSTR name) {
    if(!_wgetenv(L"VISUALC_DOCS")) return;
    ShowWindow(w,SW_SHOWNORMAL);
    RedrawWindow(w,NULL,NULL,RDW_UPDATENOW|RDW_ALLCHILDREN|RDW_INVALIDATE);
    DwmFlush();
    RECT r; GetClientRect(w,&r);
    HDC dc=GetDC(w),mem=CreateCompatibleDC(dc);
    BITMAPINFO bi={0}; void *data=NULL;
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),r.right,-r.bottom,1,32,BI_RGB};
    HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&data,NULL,0);
    if(bmp) {
        SelectObject(mem,bmp);
        if(BitBlt(mem,0,0,r.right,r.bottom,dc,0,0,SRCCOPY)) {
            GdiFlush();
            FILE *out=_wfopen(name,L"wb");
            if(out) {
                fwrite(&r.right,4,1,out); fwrite(&r.bottom,4,1,out);
                fwrite(data,4,r.right*r.bottom,out); fclose(out);
            }
        }
    }
    DeleteDC(mem); DeleteObject(bmp); ReleaseDC(w,dc);
}
/* Pixels on screen that change when the whole window is painted again. Those
   were left behind by a switch. */
static int stale_pixels(void) {
    RECT r; GetClientRect(frame,&r); int n=r.right*r.bottom,wrong=0; DWORD *shot[2]={0};
    HDC dc=GetDC(frame),mem=CreateCompatibleDC(dc); HBITMAP bmp[2]; BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),r.right,-r.bottom,1,32,BI_RGB};
    for(int i=0;i<2;i++) {
        if(i) RedrawWindow(frame,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
        DwmFlush(); bmp[i]=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void **)&shot[i],NULL,0); if(!bmp[i]) return -1;
        HGDIOBJ old=SelectObject(mem,bmp[i]); BitBlt(mem,0,0,r.right,r.bottom,dc,0,0,SRCCOPY); GdiFlush(); SelectObject(mem,old);
    }
    /* Rich Edit may be one step of a color off, which nobody can see. */
    for(int i=0;i<n;i++) for(int c=0;c<24;c+=8) if(abs((int)(shot[0][i]>>c&255)-(int)(shot[1][i]>>c&255))>8) { wrong++; break; }
    DeleteObject(bmp[0]); DeleteObject(bmp[1]); DeleteDC(mem); ReleaseDC(frame,dc); return wrong;
}
/* Nothing in a dialog may be cut off, overlap or leave its words without room. */
static int cramped(HWND w,PCWSTR name) {
    RECT all,r,o; int bad=0; GetClientRect(w,&all);
    for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        wchar_t cls[32],s[400]; if(!(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)) continue;
        GetClassNameW(c,cls,32); GetWindowTextW(c,s,400); GetWindowRect(c,&r); MapWindowPoints(NULL,w,(POINT *)&r,2);
        if(r.left<0 || r.top<0 || r.right>all.right || r.bottom>all.bottom) { wprintf(L"%s: %s %d is cut off\n",name,cls,GetDlgCtrlID(c)); bad=1; }
        for(HWND d=GetWindow(c,GW_HWNDNEXT);d;d=GetWindow(d,GW_HWNDNEXT)) {
            if(!(GetWindowLongPtrW(d,GWL_STYLE)&WS_VISIBLE)) continue;
            GetWindowRect(d,&o); MapWindowPoints(NULL,w,(POINT *)&o,2);
            if(IntersectRect(&o,&o,&r)) { wchar_t t[60]; GetWindowTextW(d,t,60); wprintf(L"%s: \"%.40s\" overlaps \"%.40s\"\n",name,s,t); bad=1; }
        }
        int button=!_wcsicmp(cls,L"Button"); if((!button && _wcsicmp(cls,L"Static")) || !*s) continue;
        HDC dc=GetDC(c); HGDIOBJ old=SelectObject(dc,(HFONT)SendMessageW(c,WM_GETFONT,0,0)); RECT need={0,0,r.right-r.left,0}; SIZE one;
        GetTextExtentPoint32W(dc,s,(int)wcslen(s),&one); DrawTextW(dc,s,-1,&need,DT_CALCRECT|DT_WORDBREAK); SelectObject(dc,old); ReleaseDC(c,dc);
        int check=button && (GetWindowLongPtrW(c,GWL_STYLE)&BS_TYPEMASK)==BS_AUTOCHECKBOX,room=r.right-r.left-(check?dress_dip(w,22):button?dress_dip(w,8):0);
        if(button?one.cx>room:need.bottom>r.bottom-r.top+2) { wprintf(L"%s: \"%.60s\" needs %ld of %d, %ld high of %ld\n",name,s,one.cx,room,need.bottom,r.bottom-r.top); bad=1; }
    }
    return bad;
}
static int dialogs_fit(void) {
    static const struct { int id; DLGPROC proc; } all[]={{102,settings_dialog},{103,options_dialog},{104,about_dialog},{106,control_dialog},{107,form_dialog},{108,menus_dialog},{109,goto_dialog},{110,file_dialog},{111,functions_dialog},{112,search_dialog},{113,new_dialog},{115,bars_dialog}};
    int bad=0; dirty=0; new_click(app); add(0,24,24,NULL);
    for(size_t i=0;i<_countof(all);i++) {
        HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(all[i].id),frame,all[i].proc); wchar_t name[40]; if(!w) return 1;
        for(int page=0;page<(all[i].id==103?6:1);page++) {
            if(all[i].id==103) { SendDlgItemMessageW(w,301,LB_SETCURSEL,(WPARAM)page,0); SendMessageW(w,WM_COMMAND,MAKEWPARAM(301,LBN_SELCHANGE),(LPARAM)GetDlgItem(w,301)); wprintf(L"Settings page %d is %d high\n",page,optionBottom); }
            swprintf_s(name,40,L"build\\fit%d-%d.bgra",all[i].id,page); bad|=cramped(w,name); preview(w,name);
        }
        DestroyWindow(w);
    }
    dirty=0; return bad;
}
int visual_test(void) {
    set_theme(app,2);
    ShowWindow(frame,SW_SHOWNORMAL);
    if(_wgetenv(L"VISUALC_DOCS")) {
        SetWindowPos(frame,NULL,20,20,dip(1280),dip(860),SWP_NOZORDER);
        preview(frame,L"build\\designer.bgra");
        switch_view(1); { editor_text(); int at=(int)(wcsstr(codeText,L"ui_set")-codeText); SendMessageW(app->source,EM_SETSEL,at,at); } refresh_navigation(); preview(frame,L"build\\editor.bgra"); switch_view(0);
    }
    for(int i=0;i<3;i++) {
        HWND w=CreateDialogW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(102+i),frame,
            i==0?settings_dialog:i==1?options_dialog:about_dialog);
        if(!w) return 215;
        if(i!=1) preview(w,i==0?L"build\\project.bgra":L"build\\about.bgra");
        if(i==1) for(int page=0;page<6;page++) {
            static const wchar_t *const files[]={L"options",L"options-editor",L"options-colors",L"options-errors",L"options-designer",L"options-projects"}; wchar_t file[60];
            SendDlgItemMessageW(w,301,LB_SETCURSEL,(WPARAM)page,0); SendMessageW(w,WM_COMMAND,MAKEWPARAM(301,LBN_SELCHANGE),(LPARAM)GetDlgItem(w,301));
            swprintf_s(file,60,L"build\\%s.bgra",files[page]); preview(w,file);
            if(page==2 && SendDlgItemMessageW(w,SCHEME_ID,CB_GETCOUNT,0,0)!=_countof(schemes)+2) return 216;
        }
        if(i==2 && !GetWindowTextLengthW(GetDlgItem(w,401))) return 217;
        DestroyWindow(w);
    }
    if(dialogs_fit()) return 218;
    new_click(app); settings.theme=2;
    add(3,24,24,NULL); add(4,24,64,NULL); add(4,24,104,NULL);
    add(5,216,24,NULL); add(6,216,72,NULL); add(2,24,152,NULL);
    add(1,24,206,NULL);
    wcscpy(doc.controls[0].text,L"Use dark theme");
    wcscpy(doc.controls[1].text,L"First option");
    wcscpy(doc.controls[2].text,L"Second option");
    wcscpy(doc.controls[0].event,L"toggle");
    wcscpy(doc.controls[5].text,L"Text input");
    set_source_text(0,L"#include \"Main.ui.h\"\r\nvoid toggle(Main *f) { ui_text(f->label1,ui_checked(f->check1)?L\"Checked\":L\"Unchecked\"); }\r\n");
    if(!launch_fixture()) return 218;
    HWND check=GetDlgItem(testWindow,100),radio=GetDlgItem(testWindow,101),other=GetDlgItem(testWindow,102);
    SendMessageW(check,BM_CLICK,0,0);
    int ok=fixture_text(106,L"Checked") && SendMessageW(check,BM_GETCHECK,0,0)==BST_CHECKED;
    SendMessageW(radio,BM_CLICK,0,0); SendMessageW(other,BM_CLICK,0,0);
    ok=ok && !SendMessageW(radio,BM_GETCHECK,0,0) && SendMessageW(other,BM_GETCHECK,0,0)==BST_CHECKED;
    preview(testWindow,L"build\\controls.bgra");
    SendMessageW(check,BM_CLICK,0,0);
    ok=ok && fixture_text(106,L"Unchecked");
    end_fixture();
    return ok?0:219;
}
