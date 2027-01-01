/* Keep the native window class, accessibility, input, focus and check state.
   Only take over the painted face of controls which ignore WM_CTLCOLOR. */
#include <commctrl.h>
#include <uxtheme.h>
#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"uxtheme.lib")
static BOOL darkMode,highContrast;
enum { VC_CHECK_FACE=1, VC_RADIO_FACE, VC_COMBO_FACE, VC_GROUP_FACE, VC_PUSH_FACE, VC_SCROLL_FACE };
static void paint_native(HWND c,HDC dc,int kind) {
    RECT r; GetClientRect(c,&r);
    int saved=SaveDC(dc),height=r.bottom,width=r.right;
    int unit=MulDiv(16,GetDpiForWindow(c),96);
    int gap=max(2,unit/4),mid=height/2;
    BOOL enabled=IsWindowEnabled(c),focus=GetFocus()==c;
    COLORREF text=enabled?fg:RGB((GetRValue(fg)+GetRValue(bg))/2,(GetGValue(fg)+GetGValue(bg))/2,(GetBValue(fg)+GetBValue(bg))/2);
    HFONT f=(HFONT)SendMessageW(c,WM_GETFONT,0,0);
    SelectObject(dc,f?f:normal); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,text);
    SelectObject(dc,GetStockObject(DC_PEN)); SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,focus?accent:text);
    wchar_t caption[512]; GetWindowTextW(c,caption,_countof(caption));
    UINT flags=DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS;
    if(SendMessageW(c,WM_QUERYUISTATE,0,0)&UISF_HIDEACCEL) flags|=DT_HIDEPREFIX;
    if(kind==VC_GROUP_FACE) {
        SelectObject(dc,GetStockObject(NULL_BRUSH));
        Rectangle(dc,0,unit/2,width,height);
        r.left=gap*2; r.bottom=unit+gap;
        SetBkMode(dc,OPAQUE); SetBkColor(dc,bg);
    } else if(kind==VC_SCROLL_FACE) {
        SCROLLINFO si={sizeof si,SIF_ALL}; GetScrollInfo(c,SB_CTL,&si);
        int vert=!!(GetWindowLongPtrW(c,GWL_STYLE)&SBS_VERT);
        int len=vert?height:width,edge=min(unit,len/3),thumb=min(unit,len-2*edge);
        int at=edge+MulDiv(si.nPos-si.nMin,max(0,len-2*edge-thumb),max(1,si.nMax-si.nMin));
        SetDCBrushColor(dc,face); FillRect(dc,&r,GetStockObject(DC_BRUSH));
        RECT knob=vert?(RECT){2,at,width-2,at+thumb}:(RECT){at,2,at+thumb,height-2};
        SetDCBrushColor(dc,accent); FillRect(dc,&knob,GetStockObject(DC_BRUSH));
        for(int i=0;i<2;i++) {
            RECT arrow=vert?(RECT){0,i*(len-edge),width,i*(len-edge)+edge}:(RECT){i*(len-edge),0,i*(len-edge)+edge,height};
            DrawTextW(dc,vert?(i?L"▼":L"▲"):(i?L"▶":L"◀"),1,&arrow,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        RestoreDC(dc,saved); return;
    } else if(kind==VC_COMBO_FACE || kind==VC_PUSH_FACE) {
        BOOL push=kind==VC_PUSH_FACE;
        BOOL down=push?(SendMessageW(c,BM_GETSTATE,0,0)&BST_PUSHED)!=0:(BOOL)SendMessageW(c,CB_GETDROPPEDSTATE,0,0);
        int primary=push && GetPropW(c,L"VisualC.Primary")!=NULL;
        COLORREF fill=primary?(down?RGB(19,83,186):RGB(26,104,213)):push?(down?field:face):(down?face:field);
        SetDCBrushColor(dc,fill);
        SetDCPenColor(dc,focus || down?accent:push?fill:face);
        if(push) {
            FillRect(dc,&r,surface);
            RoundRect(dc,0,0,width,height,gap*3,gap*3);
            if(primary) SetTextColor(dc,RGB(255,255,255));
        } else Rectangle(dc,0,0,width,height);
        InflateRect(&r,-gap,0);
        if(push) flags|=DT_CENTER;
        else {
            int x=width-3*gap;
            POINT tri[]={{x-gap,mid-gap/2},{x+gap,mid-gap/2},{x,mid+gap}};
            SetDCPenColor(dc,text); SetDCBrushColor(dc,text); Polygon(dc,tri,3);
            r.right-=unit+gap; flags|=DT_NOPREFIX;
        }
    } else {
        FillRect(dc,&r,surface);
        int n=min(unit,max(4,height-2)),top=mid-n/2;
        BOOL checked=SendMessageW(c,BM_GETCHECK,0,0)==BST_CHECKED;
        COLORREF mark=enabled?accent:text;
        SetDCPenColor(dc,checked?mark:text);
        SetDCBrushColor(dc,checked?mark:field);
        if(kind==VC_RADIO_FACE) {
            Ellipse(dc,1,top,1+n,top+n);
            if(checked) { SetDCBrushColor(dc,field); Ellipse(dc,1+gap,top+gap,1+n-gap,top+n-gap); }
        } else {
            Rectangle(dc,1,top,1+n,top+n);
            if(checked) {
                POINT tick[]={{1+n/6,mid},{1+n*2/5,mid+n/4},{1+n*5/6,mid-n/4}};
                HPEN pen=CreatePen(PS_SOLID,max(2,n/7),field);
                HGDIOBJ old=SelectObject(dc,pen); Polyline(dc,tick,3); SelectObject(dc,old); DeleteObject(pen);
            }
        }
        r.left=n+gap+2;
    }
    DrawTextW(dc,caption,-1,&r,flags);
    if(focus && !(SendMessageW(c,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)) {
        InflateRect(&r,-2,-2); DrawFocusRect(dc,&r);
    }
    RestoreDC(dc,saved);
}
static LRESULT CALLBACK native_face(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR kind) {
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(c,native_face,id);
    if(!highContrast) {
        if(msg==WM_ERASEBKGND) return 1;
        if(msg==WM_PAINT || msg==WM_PRINTCLIENT) {
            PAINTSTRUCT ps;
            HDC dc=msg==WM_PAINT?BeginPaint(c,&ps):(HDC)wp;
            paint_native(c,dc,(int)kind);
            if(msg==WM_PAINT) EndPaint(c,&ps);
            return 0;
        }
        if(msg==BM_SETCHECK || msg==BM_SETSTATE || msg==WM_ENABLE || msg==WM_SETFOCUS ||
           msg==WM_KILLFOCUS || msg==WM_SETTEXT || msg==CB_SETCURSEL || msg==CB_SHOWDROPDOWN ||
           msg==WM_UPDATEUISTATE || msg==WM_LBUTTONUP || msg==WM_KEYUP || msg==SBM_SETPOS) {
            LRESULT result=DefSubclassProc(c,msg,wp,lp);
            InvalidateRect(c,NULL,FALSE); return result;
        }
    }
    return DefSubclassProc(c,msg,wp,lp);
}
static void theme_child(HWND c) {
    wchar_t cls[48]; GetClassNameW(c,cls,48);
    int style=(int)GetWindowLongPtrW(c,GWL_STYLE),kind=0;
    if(!_wcsicmp(cls,L"Button")) {
        switch(style&BS_TYPEMASK) {
        case BS_AUTOCHECKBOX: case BS_CHECKBOX: kind=VC_CHECK_FACE; break;
        case BS_AUTORADIOBUTTON: case BS_RADIOBUTTON: kind=VC_RADIO_FACE; break;
        case BS_GROUPBOX: kind=VC_GROUP_FACE; break;
        case BS_PUSHBUTTON: case BS_DEFPUSHBUTTON: kind=VC_PUSH_FACE; break;
        }
    } else if(!_wcsicmp(cls,L"ComboBox") && (style&3)==CBS_DROPDOWNLIST) kind=VC_COMBO_FACE;
    else if(!_wcsicmp(cls,L"ScrollBar")) kind=VC_SCROLL_FACE;
    if(!_wcsicmp(cls,L"Edit") && (GetWindowLongPtrW(c,GWL_EXSTYLE)&WS_EX_CLIENTEDGE)) {
        SetWindowLongPtrW(c,GWL_EXSTYLE,GetWindowLongPtrW(c,GWL_EXSTYLE)&~WS_EX_CLIENTEDGE);
        SetWindowLongPtrW(c,GWL_STYLE,style|WS_BORDER);
        SetWindowPos(c,NULL,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);
    }
    if(kind) SetWindowSubclass(c,native_face,1,kind);
    PCWSTR themeName=darkMode?L"DarkMode_Explorer":NULL;
    SetWindowTheme(c,themeName,NULL);
    if(kind==VC_COMBO_FACE) {
        COMBOBOXINFO info={sizeof info};
        if(GetComboBoxInfo(c,&info)) SetWindowTheme(info.hwndList,themeName,NULL);
    }
    if(!_wcsicmp(cls,L"RICHEDIT50W")) {
        SendMessageW(c,EM_SETBKGNDCOLOR,0,field);
#ifndef IDE
        CHARFORMAT2W cf={0}; cf.cbSize=sizeof cf; cf.dwMask=CFM_COLOR; cf.crTextColor=fg;
        SendMessageW(c,EM_SETCHARFORMAT,SCF_ALL,(LPARAM)&cf);
        SendMessageW(c,EM_SETCHARFORMAT,SCF_DEFAULT,(LPARAM)&cf);
#endif
    }
}
#ifdef IDE
static BOOL CALLBACK theme_descendant(HWND c,LPARAM param) {
    (void)param; theme_child(c); return TRUE;
}
void theme_window(HWND w) {
    DwmSetWindowAttribute(w,DWMWA_USE_IMMERSIVE_DARK_MODE,&darkMode,sizeof darkMode);
    EnumChildWindows(w,theme_descendant,0);
}
#endif
