/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Keep the native window class, accessibility, input, focus and check state.
   Only take over the painted face of controls which ignore WM_CTLCOLOR. */
#include <commctrl.h>
#include <uxtheme.h>
#include "smooth.inc"
#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"uxtheme.lib")
enum { VC_CHECK_FACE=1, VC_RADIO_FACE, VC_COMBO_FACE, VC_GROUP_FACE, VC_PUSH_FACE, VC_SCROLL_FACE };
static COLORREF between(COLORREF a,COLORREF b,int p) {
    return RGB((GetRValue(a)*p+GetRValue(b)*(100-p))/100,(GetGValue(a)*p+GetGValue(b)*(100-p))/100,(GetBValue(a)*p+GetBValue(b)*(100-p))/100);
}
static void paint_native(HWND c,HDC dc,int kind) {
    RECT r; GetClientRect(c,&r);
    int saved=SaveDC(dc),height=r.bottom,width=r.right;
    int unit=MulDiv(16,GetDpiForWindow(c),96);
    int gap=max(2,unit/4),mid=height/2;
    BOOL enabled=IsWindowEnabled(c),focus=GetFocus()==c;
    COLORREF text=ink_of(c,fg);
    HFONT f=(HFONT)SendMessageW(c,WM_GETFONT,0,0);
    SelectObject(dc,f?f:normal); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,text);
    SelectObject(dc,GetStockObject(DC_PEN)); SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,focus?accent:text);
    wchar_t caption[512]; GetWindowTextW(c,caption,_countof(caption));
    UINT flags=DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS;
    if(SendMessageW(c,WM_QUERYUISTATE,0,0)&UISF_HIDEACCEL) flags|=DT_HIDEPREFIX;
    if(kind==VC_GROUP_FACE) {
        /* Nothing else paints the inside. Controls on top of it stay as they are. */
        int clip=SaveDC(dc);
        for(HWND w=GetWindow(c,GW_HWNDPREV);w;w=GetWindow(w,GW_HWNDPREV)) if(IsWindowVisible(w)) {
            RECT other; GetWindowRect(w,&other); MapWindowPoints(NULL,c,(POINT *)&other,2);
            ExcludeClipRect(dc,other.left,other.top,other.right,other.bottom);
        }
        SetDCBrushColor(dc,bg); FillRect(dc,&r,GetStockObject(DC_BRUSH)); RestoreDC(dc,clip);
        smooth_round(dc,0,unit/2,width,height-unit/2,gap*2,NO_FILL,between(fg,bg,35),1);
        r.left=gap*2; r.bottom=unit+gap;
        SetBkMode(dc,OPAQUE); SetBkColor(dc,back_of(c,bg));
    } else if(kind==VC_SCROLL_FACE) {
        SCROLLINFO si={sizeof si,SIF_ALL}; GetScrollInfo(c,SB_CTL,&si);
        int vert=!!(GetWindowLongPtrW(c,GWL_STYLE)&SBS_VERT);
        int len=vert?height:width,edge=min(unit,len/3),thumb=min(unit,len-2*edge);
        int at=edge+MulDiv(si.nPos-si.nMin,max(0,len-2*edge-thumb),max(1,si.nMax-si.nMin));
        SetDCBrushColor(dc,face); FillRect(dc,&r,GetStockObject(DC_BRUSH));
        RECT knob=vert?(RECT){2,at,width-2,at+thumb}:(RECT){at,2,at+thumb,height-2};
        smooth_round(dc,knob.left,knob.top,knob.right-knob.left,knob.bottom-knob.top,gap+gap/2,enabled?accent:between(text,bg,45),enabled?accent:between(text,bg,45),0);
        for(int i=0;i<2;i++) {
            float at_=i*(len-edge)+edge/2.f;
            smooth_triangle(dc,vert?width/2.f:at_,vert?at_:height/2.f,unit/4.f,vert?!i:2+i,text);
        }
        RestoreDC(dc,saved); return;
    } else if(kind==VC_COMBO_FACE || kind==VC_PUSH_FACE) {
        BOOL push=kind==VC_PUSH_FACE;
        BOOL down=push?(SendMessageW(c,BM_GETSTATE,0,0)&BST_PUSHED)!=0:(BOOL)SendMessageW(c,CB_GETDROPPEDSTATE,0,0);
        int primary=push && GetPropW(c,L"VisualC.Primary")!=NULL;
        COLORREF fill=primary?(down?RGB(19,83,186):RGB(26,104,213)):push?(down?field:face):down?face:back_of(c,field);
        COLORREF rim=focus || down?accent:push?fill:between(fg,bg,35);
        if(push) {
            FillRect(dc,&r,surface);
            smooth_round(dc,0,0,width,height,gap*3,fill,rim,1);
            if(primary) SetTextColor(dc,RGB(255,255,255));
        } else { FillRect(dc,&r,surface); smooth_round(dc,0,0,width,height,gap*2,fill,rim,1); }
        InflateRect(&r,push?-gap:-2*gap,0);
        if(push) flags|=DT_CENTER;
        else {
            int x=width-3*gap;
            smooth_arrow(dc,(float)x,height/2.f,(float)gap,0,text);
            r.right-=unit+gap; flags|=DT_NOPREFIX;
#ifndef IDE
            int row=GetPropW(c,L"VCIcons")?(int)SendMessageW(c,CB_GETCURSEL,0,0):-1;
            if(row>=0) r.left+=vc_icon(dc,(int)SendMessageW(c,CB_GETITEMDATA,(WPARAM)row,0),r.left,0,height,unit);
#endif
        }
    } else {
        SetDCBrushColor(dc,back_of(c,bg)); FillRect(dc,&r,GetStockObject(DC_BRUSH));
        int n=min(unit,max(4,height-2)),top=mid-n/2;
        BOOL checked=SendMessageW(c,BM_GETCHECK,0,0)==BST_CHECKED;
        COLORREF mark=enabled?accent:text;
        COLORREF ring=focus?accent:checked?mark:between(text,bg,65); int thick=focus?max(2,n/8):max(1,n/16);
        if(kind==VC_RADIO_FACE) {
            int dot=n-2*max(2,n*5/16); dot+=(dot^n)&1;
            smooth_oval(dc,1,top,n,n,checked?mark:field,ring,thick);
            if(checked) smooth_oval(dc,1+(n-dot)/2,top+(n-dot)/2,dot,dot,field,field,0);
        } else {
            smooth_round(dc,1,top,n,n,gap*3/2,checked?mark:field,ring,thick);
            if(checked) {
                Spot tick[]={{1+n*.25f,top+n*.52f},{1+n*.43f,top+n*.70f},{1+n*.76f,top+n*.31f}};
                smooth_line(dc,tick,3,n*.125f,field,0);
            }
        }
        r.left=n+gap+4;
    }
    if(kind==VC_COMBO_FACE && !*caption && GetPropW(c,L"VCCue")) {
        lstrcpynW(caption,GetPropW(c,L"VCCue"),512);
        SetTextColor(dc,RGB((GetRValue(fg)+GetRValue(bg))/2,(GetGValue(fg)+GetGValue(bg))/2,(GetBValue(fg)+GetBValue(bg))/2));
    }
    DrawTextW(dc,caption,-1,&r,flags);
    if(focus && kind==VC_PUSH_FACE && !(SendMessageW(c,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)) {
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
            if(kind==VC_GROUP_FACE || msg!=WM_PAINT) paint_native(c,dc,(int)kind);
            else {
                /* Mixed pixels must never be seen half done. */
                RECT r; GetClientRect(c,&r); HDC page=CreateCompatibleDC(dc); HBITMAP sheet=CreateCompatibleBitmap(dc,max(1,r.right),max(1,r.bottom)); HGDIOBJ old=SelectObject(page,sheet);
                paint_native(c,page,(int)kind); BitBlt(dc,0,0,r.right,r.bottom,page,0,0,SRCCOPY);
                SelectObject(page,old); DeleteObject(sheet); DeleteDC(page);
            }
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
/* A single-line box centers its text, keeps clear of the border and shows
   the focus. Windows would put the text against the top edge. */
static LRESULT CALLBACK edit_face(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(c,edit_face,id);
    if(highContrast) return DefSubclassProc(c,msg,wp,lp);
    if(msg==WM_NCCALCSIZE) {
        RECT *r=(RECT *)lp; TEXTMETRICW t; HDC dc=GetDC(c);
        HFONT f=(HFONT)SendMessageW(c,WM_GETFONT,0,0); HGDIOBJ old=f?SelectObject(dc,f):NULL;
        GetTextMetricsW(dc,&t); if(old) SelectObject(dc,old); ReleaseDC(c,dc);
        int side=MulDiv(6,GetDpiForWindow(c),96),space=r->bottom-r->top-t.tmHeight,above=max(1,space/2);
        if(r->right-r->left>3*side) { r->left+=side; r->right-=side; }
        if(space>1) { r->top+=above; r->bottom-=max(1,space-above); }
        return 0;
    }
    if(msg==WM_NCPAINT) {
        RECT r,in; GetWindowRect(c,&r); GetClientRect(c,&in); MapWindowPoints(c,NULL,(POINT *)&in,2);
        HDC dc=GetWindowDC(c); int saved=SaveDC(dc),round=MulDiv(8,GetDpiForWindow(c),96);
        ExcludeClipRect(dc,in.left-r.left,in.top-r.top,in.right-r.left,in.bottom-r.top); OffsetRect(&r,-r.left,-r.top);
        int still=!IsWindowEnabled(c) || (GetWindowLongPtrW(c,GWL_STYLE)&ES_READONLY);
        COLORREF fill=back_of(c,still?bg:field);
        FillRect(dc,&r,surface);
        COLORREF rim=!(GetWindowLongPtrW(c,GWL_STYLE)&WS_BORDER)?fill:GetFocus()==c?accent:between(fg,bg,35);
        smooth_round(dc,0,0,r.right,r.bottom,round,fill,rim,1);
        RestoreDC(dc,saved); ReleaseDC(c,dc); return 0;
    }
    if(msg==WM_NCHITTEST) return HTCLIENT;
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS || msg==WM_ENABLE || msg==EM_SETREADONLY || msg==WM_SETFONT) {
        LRESULT result=DefSubclassProc(c,msg,wp,lp);
        if(msg==WM_SETFONT) SetWindowPos(c,NULL,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);
        RedrawWindow(c,NULL,NULL,RDW_INVALIDATE|RDW_FRAME); return result;
    }
    return DefSubclassProc(c,msg,wp,lp);
}
/* Plain list boxes get centered rows, a quiet frame and the accent color. */
static LRESULT CALLBACK list_face(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(c,list_face,id);
    if(highContrast) return DefSubclassProc(c,msg,wp,lp);
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_NCPAINT) {
        LRESULT result=DefSubclassProc(c,msg,wp,lp);
        if(GetWindowLongPtrW(c,GWL_STYLE)&WS_BORDER) {
            RECT r; GetWindowRect(c,&r); OffsetRect(&r,-r.left,-r.top);
            HDC dc=GetWindowDC(c); SetDCBrushColor(dc,GetFocus()==c?accent:between(fg,bg,35)); FrameRect(dc,&r,GetStockObject(DC_BRUSH)); ReleaseDC(c,dc);
        }
        return result;
    }
    if(msg==WM_PAINT) {
        PAINTSTRUCT ps; RECT all; GetClientRect(c,&all);
        HDC screen=BeginPaint(c,&ps),dc=CreateCompatibleDC(screen);
        HBITMAP page=CreateCompatibleBitmap(screen,max(1,all.right),max(1,all.bottom)); HGDIOBJ old=SelectObject(dc,page);
        HFONT font=(HFONT)SendMessageW(c,WM_GETFONT,0,0); HGDIOBJ oldFont=font?SelectObject(dc,font):NULL;
        HBRUSH brush=(HBRUSH)SendMessageW(GetParent(c),WM_CTLCOLORLISTBOX,(WPARAM)dc,(LPARAM)c);
        COLORREF text=GetTextColor(dc); int pad=MulDiv(7,GetDpiForWindow(c),96),n=(int)SendMessageW(c,LB_GETCOUNT,0,0);
        FillRect(dc,&all,brush?brush:surface); SetBkMode(dc,TRANSPARENT);
        for(int i=(int)SendMessageW(c,LB_GETTOPINDEX,0,0);i<n;i++) {
            RECT r; if(SendMessageW(c,LB_GETITEMRECT,(WPARAM)i,(LPARAM)&r)==LB_ERR || r.top>=all.bottom) break;
            int chosen=SendMessageW(c,LB_GETSEL,(WPARAM)i,0)>0,size=(int)SendMessageW(c,LB_GETTEXTLEN,(WPARAM)i,0);
            wchar_t *s=size>=0?malloc(((size_t)size+1)*sizeof *s):NULL; if(!s) continue;
            *s=0; SendMessageW(c,LB_GETTEXT,(WPARAM)i,(LPARAM)s);
            PCWSTR shown=s; COLORREF tone=IsWindowEnabled(c)?text:between(fg,bg,45);
            if(chosen) { SetDCBrushColor(dc,RGB(26,104,213)); FillRect(dc,&r,GetStockObject(DC_BRUSH)); tone=RGB(255,255,255); }
#ifdef IDE
            if(!wcsncmp(s,L"—  ",3)) { shown=s+3; if(!chosen) tone=accent; }
#endif
            SetTextColor(dc,tone); r.left+=pad; r.right-=pad;
#ifndef IDE
            if(GetPropW(c,L"VCIcons")) r.left+=vc_icon(dc,(int)SendMessageW(c,LB_GETITEMDATA,(WPARAM)i,0),r.left,r.top,r.bottom-r.top,MulDiv(16,GetDpiForWindow(c),96));
#endif
            DrawTextW(dc,shown,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS); free(s);
        }
        BitBlt(screen,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right-ps.rcPaint.left,ps.rcPaint.bottom-ps.rcPaint.top,dc,ps.rcPaint.left,ps.rcPaint.top,SRCCOPY);
        if(oldFont) SelectObject(dc,oldFont);
        SelectObject(dc,old); DeleteObject(page); DeleteDC(dc); EndPaint(c,&ps); return 0;
    }
    LRESULT result=DefSubclassProc(c,msg,wp,lp);
    /* The system draws a changed selection at once, in its own colors. */
    if(msg==LB_SETCURSEL || msg==LB_SETSEL || msg==LB_SELITEMRANGE || msg==LB_SETTOPINDEX || msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP || msg==WM_KEYDOWN || msg==WM_CHAR ||
       msg==WM_VSCROLL || msg==WM_MOUSEWHEEL || msg==WM_ENABLE || msg==WM_TIMER || (msg==WM_MOUSEMOVE && GetCapture()==c)) InvalidateRect(c,NULL,FALSE);
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS) RedrawWindow(c,NULL,NULL,RDW_INVALIDATE|RDW_FRAME);
    return result;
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
    if((!_wcsicmp(cls,L"Edit") || !_wcsicmp(cls,L"RICHEDIT50W")) && (GetWindowLongPtrW(c,GWL_EXSTYLE)&WS_EX_CLIENTEDGE)) {
        SetWindowLongPtrW(c,GWL_EXSTYLE,GetWindowLongPtrW(c,GWL_EXSTYLE)&~WS_EX_CLIENTEDGE);
        SetWindowLongPtrW(c,GWL_STYLE,style|WS_BORDER);
        SetWindowPos(c,NULL,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);
    }
    if(!_wcsicmp(cls,L"Edit") && !(style&ES_MULTILINE)
#ifdef IDE
        && (GetWindowLongPtrW(c,GWL_STYLE)&WS_BORDER)
#endif
        ) {
        wchar_t parent[32]=L""; GetClassNameW(GetParent(c),parent,32);
        if(_wcsicmp(parent,L"ComboBox")) {
            SetWindowSubclass(c,edit_face,1,0);
            SetWindowPos(c,NULL,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);
        }
    }
    if(!_wcsicmp(cls,L"ListBox") && !(style&(LBS_OWNERDRAWFIXED|LBS_OWNERDRAWVARIABLE|LBS_MULTICOLUMN|LBS_USETABSTOPS))) {
        if(GetWindowLongPtrW(c,GWL_EXSTYLE)&WS_EX_CLIENTEDGE) {
            SetWindowLongPtrW(c,GWL_EXSTYLE,GetWindowLongPtrW(c,GWL_EXSTYLE)&~WS_EX_CLIENTEDGE); SetWindowLongPtrW(c,GWL_STYLE,style|WS_BORDER);
            SetWindowPos(c,NULL,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);
        }
        SetWindowSubclass(c,list_face,1,0);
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
