/* Reuse one offscreen surface per window. Only copy the damaged region. */
typedef struct { HDC dc; HBITMAP bitmap; int width,height,saved; } PaintBuffer;
static PaintBuffer chromeBuffer,sheetBuffer,*panelBuffer;
static HDC begin_buffer(PaintBuffer *b,HDC target,RECT rect) {
    int width=rect.right-rect.left,height=rect.bottom-rect.top;
    if (width<1 || height<1) return target;
    if (!b->dc) b->dc=CreateCompatibleDC(target);
    if (!b->dc) return target;
    if (width>b->width || height>b->height) {
        HBITMAP bitmap=CreateCompatibleBitmap(target,width,height);
        if (!bitmap) return target;
        SelectObject(b->dc,bitmap);
        if (b->bitmap) DeleteObject(b->bitmap);
        b->bitmap=bitmap; b->width=width; b->height=height;
    }
    b->saved=SaveDC(b->dc);
    SetViewportOrgEx(b->dc,-rect.left,-rect.top,NULL);
    IntersectClipRect(b->dc,rect.left,rect.top,rect.right,rect.bottom);
    return b->dc;
}
static void present_buffer(PaintBuffer *b,HDC dc,HDC target,RECT rect) {
    if (dc==target) return;
    RestoreDC(dc,b->saved);
    BitBlt(target,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,dc,0,0,SRCCOPY);
}
static void damage(HWND w,int x,int y,int width,int height) {
    RECT r={dip(x),dip(y),dip(x+width),dip(y+height)};
    InvalidateRect(w,&r,FALSE);
}

static WNDPROC old_status;
static PaintBuffer statusBuffer;
static LRESULT CALLBACK status_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_ERASEBKGND) return 1;
    if (msg==WM_SETTEXT) {
        LRESULT result=DefWindowProcW(w,msg,wp,lp);
        InvalidateRect(w,NULL,FALSE); return result;
    }
    if (msg==WM_PAINT) {
        PAINTSTRUCT ps; RECT bounds; wchar_t text[1024];
        HDC target=BeginPaint(w,&ps);
        HDC dc=begin_buffer(&statusBuffer,target,ps.rcPaint);
        GetClientRect(w,&bounds);
        DefWindowProcW(w,WM_GETTEXT,1024,(LPARAM)text);
        SetDCBrushColor(dc,panel);
        FillRect(dc,&bounds,GetStockObject(DC_BRUSH));
        SetBkMode(dc,TRANSPARENT); SetTextColor(dc,ink);
        SelectObject(dc,ui);
        DrawTextW(dc,text,-1,&bounds,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_END_ELLIPSIS);
        present_buffer(&statusBuffer,dc,target,ps.rcPaint);
        EndPaint(w,&ps); return 0;
    }
    return CallWindowProcW(old_status,w,msg,wp,lp);
}
