static void box(HDC dc,int x,int y,int w,int h,COLORREF color) {
    RECT r={dip(x),dip(y),dip(x+w),dip(y+h)};
    SetDCBrushColor(dc,color); FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void outline(HDC dc,int x,int y,int w,int h,COLORREF color) {
    RECT r={dip(x),dip(y),dip(x+w),dip(y+h)};
    SetDCBrushColor(dc,color); FrameRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void label(HDC dc,int x,int y,int w,int h,PCWSTR s,COLORREF color,int style) {
    RECT r={dip(x),dip(y),dip(x+w),dip(y+h)};
    SetTextColor(dc,color); SelectObject(dc,(style&2)?bold:ui);
    DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_NOPREFIX|DT_VCENTER|DT_END_ELLIPSIS|((style&1)?DT_CENTER:0));
}
static void metrics(void) {
    if (drag==6) return;
    int available=cw;
    zoom=clamp(min((available-32)*100/doc.width,(ch-114)*100/doc.height),10,zoomMode);
    ox=(available-z(doc.width))/2;
    oy=82+max(0,(ch-116-z(doc.height))/5);
}
static void render(HDC dc) {
    metrics();
    SetBkMode(dc,TRANSPARENT);
    box(dc,0,0,cw,ch,back);
    box(dc,0,0,cw,35,panel);
    wchar_t layoutName[32],codeName[32];
    swprintf_s(layoutName,32,L"Form%d.form",active+1); swprintf_s(codeName,32,L"Form%d.c",active+1);
    PCWSTR tabs[]={layoutName,codeName,L"state.h"};
    if(hostFile>=0) {
        tabs[0]=L"Main.form"; tabs[1]=L"Main.c";
        if(cw>400) label(dc,368,0,cw-375,34,host_files[hostFile],muted,0);
    }
    for(int i=0;i<3;i++) {
        int tx=i*119;
        box(dc,tx,0,118,34,(hostFile>=0?hostFile:view)==i?back:tile);
        if (i==(hostFile>=0?hostFile:view)) box(dc,tx,0,118,2,blue);
        label(dc,tx,1,118,33,tabs[i],i==(hostFile>=0?hostFile:view)?blue:ink,i==(hostFile>=0?hostFile:view)?3:1);
    }
    if (view) { paint_gutter(dc); return; }
    wchar_t buf[128];
    swprintf_s(buf,128,L"Grid %d    ·    %d%%",grid,zoom);
    if (cw>512) label(dc,cw-150,0,145,38,buf,muted,1);
    int fw=z(doc.width),fh=z(doc.height);
    box(dc,ox+4,oy-30,fw,fh+36,line);
    box(dc,ox,oy-34,fw,34,tile);
    label(dc,ox+12,oy-34,fw-50,34,doc.title,ink,2);
    label(dc,ox+fw-34,oy-34,34,34,L"×",muted,1);
    box(dc,ox,oy,fw,fh,panel);
    outline(dc,ox-1,oy-35,fw+2,fh+36,doc.sel<0?blue:line);
    if (!current()) box(dc,ox+fw-3,oy+fh-3,8,8,blue);
    if (zoom>=60 && grid>1)
        for (int y=(int)options.gridSize;y<doc.height;y+=(int)options.gridSize)
            for (int x=(int)options.gridSize;x<doc.width;x+=(int)options.gridSize)
                SetPixelV(dc,dip(ox+z(x)),dip(oy+z(y)),line);
    for (int j=0;j<doc.count;j++) {
        Widget *a=&doc.controls[j];
        int x=ox+z(a->x),y=oy+z(a->y),w=z(a->w),h=z(a->h),k=type_of(a->kind);
        if (k==17 || k==18) {
            SelectObject(dc,GetStockObject(DC_PEN)); SetDCPenColor(dc,ink); SelectObject(dc,GetStockObject(NULL_BRUSH));
            if(k==18) { MoveToEx(dc,dip(x),dip(y),NULL); LineTo(dc,dip(x+w),dip(y+h)); }
            else if (!_wcsicmp(a->text,L"Ellipse")) Ellipse(dc,dip(x),dip(y),dip(x+w),dip(y+h));
            else outline(dc,x,y,w,h,ink);
        } else if (k==11 || k==12) {
            box(dc,x,y,w,h,tile); int v=clamp(_wtoi(a->text),0,100);
            if(k==11) box(dc,x+(w-12)*v/100,y,12,h,blue); else box(dc,x,y+(h-12)*v/100,w,12,blue);
        } else if (k==8) {
            outline(dc,x,y+9,w,h-9,muted); label(dc,x+10,y,w-16,22,a->text,ink,0);
        } else if (k>=9) {
            box(dc,x,y,w,h,tile); outline(dc,x,y,w,h,line);
            label(dc,x,y,w,h,*a->text?a->text:a->kind,ink,1);
        } else if (k==0 || k==1) {
            box(dc,x,y,w,h,k?panel:tile);
            if (!k) outline(dc,x,y,w,h,muted);
            label(dc,x,y,w,h,a->text,ink,1);
        } else if (k==3 || k==4) {
            label(dc,x,y,20,h,k==3?L"□":L"○",ink,1);
            label(dc,x+21,y,w-21,h,a->text,ink,0);
        } else {
            box(dc,x,y,w,h,back); outline(dc,x,y,w,h,line);
            if (k==5 || k==6) {
                wchar_t list[220],*ctx;
                wcscpy(list,a->text);
                int yy=0;
                for (wchar_t *t=wcstok_s(list,L"|",&ctx);t && yy<h;t=wcstok_s(NULL,L"|",&ctx)) {
                    label(dc,x+6,y+yy,w-24,min(h-yy,26),t,ink,0);
                    if (k==5) break;
                    yy+=26;
                }
                if (k==5) label(dc,x+w-24,y,24,h,L"▾",ink,1);
            } else label(dc,x+6,y,w-12,min(30,h),a->text,ink,0);
        }
    }
    Widget *a=current();
    if (a) {
        int x=ox+z(a->x),y=oy+z(a->y),w=z(a->w),h=z(a->h);
        outline(dc,x-3,y-3,w+6,h+6,blue);
        for (int j=0;j<4;j++) box(dc,x+(j&1?w+3:-3)-3,y+(j&2?h+3:-3)-3,7,7,blue);
        swprintf_s(buf,128,L"%s    ·    %d, %d    ·    %d × %d",a->name,a->x,a->y,a->w,a->h);
    } else swprintf_s(buf,128,L"Main    ·    %d × %d    ·    %d controls",doc.width,doc.height,doc.count);
    label(dc,0,ch-32,cw,32,buf,muted,1);
    if (tool>=0 && mx>=ox && my>=oy) outline(dc,mx,my,z(tools[tool].w),z(tools[tool].h),blue);
}
static int hit(int x,int y) {
    for (int j=doc.count-1;j>=0;j--) {
        Widget *a=&doc.controls[j];
        if (x>=a->x && x<a->x+a->w && y>=a->y && y<a->y+a->h) return j;
    }
    return -1;
}
static int handle(int x,int y) {
    Widget *a=current();
    if (!a) return abs(x-ox-z(doc.width))<=7 && abs(y-oy-z(doc.height))<=7?6:0;
    for (int j=0;j<4;j++)
        if (abs(x-ox-z(a->x)-(j&1?z(a->w)+3:-3))<=6 &&
            abs(y-oy-z(a->y)-(j&2?z(a->h)+3:-3))<=6) return 2+j;
    return 0;
}
static void move_item(int x,int y) {
    if (drag==6) {
        int minw=120,minh=100;
        for(int i=0;i<doc.count;i++) {
            Widget *item=&doc.controls[i];
            minw=max(minw,item->x+item->w); minh=max(minh,item->y+item->h);
        }
        doc.width=clamp(snap(x),minw,2400); doc.height=clamp(snap(y),minh,1600); InvalidateRect(canvas,NULL,FALSE); return;
    }
    Widget *a=current(),*b=&before.controls[before.sel];
    Widget previous=*a;
    if (drag==1) {
        a->x=clamp(snap(b->x+x-sx),0,doc.width-b->w);
        a->y=clamp(snap(b->y+y-sy),0,doc.height-b->h);
    } else {
        int right=b->x+b->w,bottom=b->y+b->h;
        if ((drag-2)&1) right=clamp(snap(right+x-sx),b->x+16,doc.width);
        else a->x=clamp(snap(b->x+x-sx),0,right-16);
        if ((drag-2)&2) bottom=clamp(snap(bottom+y-sy),b->y+16,doc.height);
        else a->y=clamp(snap(b->y+y-sy),0,bottom-16);
        a->w=right-a->x; a->h=bottom-a->y;
    }
    if (previous.x==a->x && previous.y==a->y && previous.w==a->w && previous.h==a->h) return;
    RECT old={dip(ox+z(previous.x)-9),dip(oy+z(previous.y)-9),dip(ox+z(previous.x+previous.w)+9),dip(oy+z(previous.y+previous.h)+9)};
    RECT next={dip(ox+z(a->x)-9),dip(oy+z(a->y)-9),dip(ox+z(a->x+a->w)+9),dip(oy+z(a->y+a->h)+9)};
    RECT info={0,dip(ch-33),dip(cw),dip(ch)};
    InvalidateRect(canvas,&old,FALSE); InvalidateRect(canvas,&next,FALSE); InvalidateRect(canvas,&info,FALSE);
}
static LRESULT CALLBACK surface_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    int fx=unzoom(x-ox),fy=unzoom(y-oy);
    int k=-1;
    int inside=fx>=0 && fy>=0 && fx<doc.width && fy<doc.height;
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps);
        RECT r; GetClientRect(w,&r);
        static HDC dc;
        static HBITMAP buffer;
        static int bw,bh;
        int h=r.bottom;
        if (!dc) dc=CreateCompatibleDC(target);
        if (!buffer || bw<r.right || bh<h) {
            HBITMAP next=CreateCompatibleBitmap(target,r.right,h);
            if (next) {
                SelectObject(dc,next);
                if (buffer) DeleteObject(buffer);
                buffer=next; bw=r.right; bh=h;
            }
        }
        int saved=SaveDC(dc);
        IntersectClipRect(dc,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right,ps.rcPaint.bottom);
        render(dc);
        RestoreDC(dc,saved);
        BitBlt(target,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right-ps.rcPaint.left,ps.rcPaint.bottom-ps.rcPaint.top,dc,ps.rcPaint.left,ps.rcPaint.top,SRCCOPY);
        EndPaint(w,&ps); return 0;
    }
    case WM_RBUTTONUP: {
        POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        ClientToScreen(w,&p); if(view) { popup(12,p.x,p.y); return 0; } select_item(hit(fx,fy)); popup(11,p.x,p.y); return 0;
    }
    case WM_LBUTTONDBLCLK:
        if (k>=0) { tool=-1; add(k,16+doc.count*8,16+doc.count*8,NULL); }
        else if (hit(fx,fy)>=0) { select_item(hit(fx,fy)); open_event(); }
        return 0;
    case WM_LBUTTONDOWN:
        SetFocus(w);
        if (y<35 && x>=0 && x<357) { switch_view(x/119); return 0; }
        if (k>=0) { tool=k; SetCapture(w); redraw(); return 0; }
        if (view) { if (x<72) click_gutter(x,y); return 0; }
        if (tool>=0 && inside) { add(tool,fx,fy,NULL); tool=-1; return 0; }
        tool=-1;
        if (cw>512 && x>cw-150 && y<38) { grid=grid>1?1:(int)options.gridSize; redraw(); return 0; }
        drag=handle(x,y);
        if (!drag) { select_item(hit(fx,fy)); drag=current()!=NULL; }
        if (drag) { sx=fx; sy=fy; before=doc; SetCapture(w); }
        return 0;
    case WM_MOUSEMOVE:
        if (tool>=0) {
            SetCursor(LoadCursorW(NULL,IDC_CROSS));
            if (mx==x && my==y) return 0;
            for (int i=0;i<2;i++) {
                RECT r={dip(mx-2),dip(my-2),dip(mx+z(tools[tool].w)+2),dip(my+z(tools[tool].h)+2)};
                if (mx>=ox && my>=oy) InvalidateRect(canvas,&r,FALSE);
                mx=x; my=y;
            }
        }
        else if (drag) move_item(fx,fy);
        else {
            int h=handle(x,y);
            SetCursor(LoadCursorW(NULL,h?(h==2||h==5?IDC_SIZENWSE:IDC_SIZENESW):
                k>=0?IDC_HAND:hit(fx,fy)>=0?IDC_SIZEALL:IDC_ARROW));
        }
        return 0;
    case WM_LBUTTONUP:
        if (tool>=0 && inside) { add(tool,fx,fy,NULL); tool=-1; }
        else if (tool>=0 && k<0) tool=-1;
        if (drag && memcmp(&before,&doc,sizeof doc)) { push(undo,&nu,&before); clear_stack(redo,&nr); changed(); }
        drag=0; metrics(); ReleaseCapture(); redraw(); return 0;
    case WM_CAPTURECHANGED:
        if (drag) { doc=before; drag=0; redraw(); }
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
