/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Drawing on a PictureBox. Places and sizes use the same units as the form
   designer. What was drawn stays until ui_draw_clear. */
#if !defined(VC_FORM) || VC_FORM==1
static double draw_scale(UiControl c) { UINT dots=GetDpiForWindow(c); return (dots?dots:96)/96.0; }
static COLORREF draw_ink(int rgb) { return RGB(rgb>>16&255,rgb>>8&255,rgb&255); }
/* Opens the picture for drawing. A loaded picture stays below the drawing. */
static HDC draw_open(UiControl c,HGDIOBJ *old) {
    RECT r; BITMAP have; GetClientRect(c,&r); if(r.right<1 || r.bottom<1) return NULL;
    HBITMAP bitmap=GetPropW(c,L"VCImage"); HDC dc=CreateCompatibleDC(NULL); if(!dc) return NULL;
    if(!bitmap || !GetPropW(c,L"VCDrawn") || !GetObjectW(bitmap,sizeof have,&have) || have.bmWidth!=r.right || have.bmHeight!=r.bottom) {
        BITMAPINFO info={0}; void *bits; info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),r.right,-r.bottom,1,32,BI_RGB};
        HBITMAP sheet=CreateDIBSection(NULL,&info,DIB_RGB_COLORS,&bits,NULL,0); if(!sheet) { DeleteDC(dc); return NULL; }
        *old=SelectObject(dc,sheet); int back=(int)(INT_PTR)GetPropW(c,L"VCBack");
        SetDCBrushColor(dc,back?RGB((back-1)>>16&255,(back-1)>>8&255,(back-1)&255):RGB(255,255,255)); FillRect(dc,&r,GetStockObject(DC_BRUSH));
        if(bitmap && GetObjectW(bitmap,sizeof have,&have)) {
            HDC from=CreateCompatibleDC(dc); HGDIOBJ before=SelectObject(from,bitmap);
            if(GetPropW(c,L"VCAlpha")) AlphaBlend(dc,0,0,r.right,r.bottom,from,0,0,have.bmWidth,have.bmHeight,(BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
            else { SetStretchBltMode(dc,HALFTONE); StretchBlt(dc,0,0,r.right,r.bottom,from,0,0,have.bmWidth,have.bmHeight,SRCCOPY); }
            SelectObject(from,before); DeleteDC(from);
        }
        if(bitmap) DeleteObject(bitmap);
        SetPropW(c,L"VCImage",sheet); SetPropW(c,L"VCDrawn",(HANDLE)1); RemovePropW(c,L"VCAlpha");
    } else *old=SelectObject(dc,bitmap);
    return dc;
}
static void draw_close(UiControl c,HDC dc,HGDIOBJ old) { SelectObject(dc,old); DeleteDC(dc); InvalidateRect(c,NULL,FALSE); }
void ui_draw_clear(UiControl c,int color) {
    HGDIOBJ old; HDC dc=draw_open(c,&old); RECT r; if(!dc) return;
    GetClientRect(c,&r); SetDCBrushColor(dc,draw_ink(color)); FillRect(dc,&r,GetStockObject(DC_BRUSH)); draw_close(c,dc,old);
}
void ui_draw_line(UiControl c,double x1,double y1,double x2,double y2,int color,double width) {
    HGDIOBJ old; HDC dc=draw_open(c,&old); double s=draw_scale(c); if(!dc) return;
    Spot p[2]={{(float)(x1*s),(float)(y1*s)},{(float)(x2*s),(float)(y2*s)}}; smooth_line(dc,p,2,(float)(max(width,.5)*s),draw_ink(color),0); draw_close(c,dc,old);
}
void ui_draw_circle(UiControl c,double x,double y,double radius,int color) { if(radius>0) ui_draw_line(c,x,y,x,y,color,radius*2); }
void ui_draw_box(UiControl c,double x,double y,double w,double h,int color) {
    HGDIOBJ old; HDC dc=draw_open(c,&old); double s=draw_scale(c); if(!dc) return;
    RECT r={(LONG)floor(x*s+.5),(LONG)floor(y*s+.5),(LONG)floor((x+w)*s+.5),(LONG)floor((y+h)*s+.5)};
    SetDCBrushColor(dc,draw_ink(color)); FillRect(dc,&r,GetStockObject(DC_BRUSH)); draw_close(c,dc,old);
}
void ui_draw_text(UiControl c,double x,double y,const wchar_t *text,double size,int color) {
    HGDIOBJ old; HDC dc=draw_open(c,&old); double s=draw_scale(c); if(!dc) return;
    HFONT font=CreateFontW(-(int)(size*s+.5),0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI"); HGDIOBJ before=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,draw_ink(color)); TextOutW(dc,(int)(x*s),(int)(y*s),text,(int)wcslen(text));
    SelectObject(dc,before); DeleteObject(font); draw_close(c,dc,old);
}
int ui_width(UiControl c) { RECT r; GetClientRect(c,&r); return (int)(r.right/draw_scale(c)+.5); }
int ui_height(UiControl c) { RECT r; GetClientRect(c,&r); return (int)(r.bottom/draw_scale(c)+.5); }
static int draw_front(void) { DWORD id=0; GetWindowThreadProcessId(GetForegroundWindow(),&id); return id==GetCurrentProcessId(); }
int ui_mouse_x(UiControl c) { POINT p; GetCursorPos(&p); ScreenToClient(c,&p); return (int)floor(p.x/draw_scale(c)); }
int ui_mouse_y(UiControl c) { POINT p; GetCursorPos(&p); ScreenToClient(c,&p); return (int)floor(p.y/draw_scale(c)); }
int ui_mouse_down(void) { return draw_front() && (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON)&0x8000)!=0; }
int ui_key_down(int key) { return draw_front() && (GetAsyncKeyState(key)&0x8000)!=0; }
#endif
