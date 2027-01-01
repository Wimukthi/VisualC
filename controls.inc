/* Additional standard controls. Data is a lightweight in-memory record navigator. */
#include <richedit.h>
#if !defined(VC_FORM) || VC_FORM==1
int ui_value(UiControl c) { return GetScrollPos(c,SB_CTL); }
void ui_position(UiControl c,int v) { SetScrollPos(c,SB_CTL,v,TRUE); }
/* Windows Imaging decodes PNG, JPEG, GIF, BMP and TIFF. The bitmap keeps
   premultiplied alpha, so transparent artwork blends with the form. */
static HBITMAP decode(const wchar_t *path,const void *data,DWORD size,int *opaque) {
    IWICImagingFactory *factory=NULL; IWICBitmapDecoder *reader=NULL; IWICStream *stream=NULL;
    IWICBitmapFrameDecode *frame=NULL; IWICFormatConverter *pixels=NULL;
    HBITMAP bitmap=NULL; UINT w=0,h=0; void *bits=NULL;
    HRESULT hr=CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&factory);
    if(SUCCEEDED(hr) && data) {
        hr=IWICImagingFactory_CreateStream(factory,&stream);
        if(SUCCEEDED(hr)) hr=IWICStream_InitializeFromMemory(stream,(BYTE *)data,size);
        if(SUCCEEDED(hr)) hr=IWICImagingFactory_CreateDecoderFromStream(factory,(IStream *)stream,NULL,WICDecodeMetadataCacheOnDemand,&reader);
    } else if(SUCCEEDED(hr))
        hr=IWICImagingFactory_CreateDecoderFromFilename(factory,path,NULL,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&reader);
    if(SUCCEEDED(hr)) hr=IWICBitmapDecoder_GetFrame(reader,0,&frame);
    if(SUCCEEDED(hr)) hr=IWICImagingFactory_CreateFormatConverter(factory,&pixels);
    if(SUCCEEDED(hr)) hr=IWICFormatConverter_Initialize(pixels,(IWICBitmapSource *)frame,&GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,NULL,0,WICBitmapPaletteTypeCustom);
    if(SUCCEEDED(hr)) hr=IWICFormatConverter_GetSize(pixels,&w,&h);
    if(SUCCEEDED(hr) && w && h && w<=16384 && h<=16384) {
        BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),(LONG)w,-(LONG)h,1,32,BI_RGB};
        bitmap=CreateDIBSection(NULL,&info,DIB_RGB_COLORS,&bits,NULL,0);
        if(bitmap && FAILED(IWICFormatConverter_CopyPixels(pixels,NULL,w*4,w*h*4,bits))) { DeleteObject(bitmap); bitmap=NULL; }
        *opaque=1;
        if(bitmap) for(size_t i=0;i<(size_t)w*h;i++) if(((BYTE *)bits)[i*4+3]!=255) { *opaque=0; break; }
    }
    if(pixels) IWICFormatConverter_Release(pixels);
    if(frame) IWICBitmapFrameDecode_Release(frame);
    if(reader) IWICBitmapDecoder_Release(reader);
    if(stream) IWICStream_Release(stream);
    if(factory) IWICImagingFactory_Release(factory);
    return bitmap;
}
/* A resource number selects an image embedded at build time. */
int vc_picture(HWND c,const wchar_t *path,int resource) {
    int opaque=1; HBITMAP bitmap=NULL;
    if(resource) {
        HRSRC item=FindResourceW(NULL,MAKEINTRESOURCEW(resource),MAKEINTRESOURCEW(10));
        HGLOBAL data=item?LoadResource(NULL,item):NULL;
        if(data) bitmap=decode(NULL,LockResource(data),SizeofResource(NULL,item),&opaque);
    } else bitmap=decode(path,NULL,0,&opaque);
    if(!bitmap) return 0;
    HANDLE old=RemovePropW(c,L"VCImage");
    if(old) DeleteObject(old);
    SetPropW(c,L"VCImage",bitmap); SetPropW(c,L"VCAlpha",(HANDLE)(INT_PTR)!opaque);
    InvalidateRect(c,NULL,TRUE); return 1;
}
int ui_picture(UiControl c,const wchar_t *path) { return vc_picture(c,path,0); }
void ui_directory(UiControl c,const wchar_t *path,int dirs) {
    wchar_t query[512];
    if (wcslen(path)>480) return;
    swprintf_s(query,512,dirs?L"%s\\*":L"%s",path);
    SendMessageW(c,LB_RESETCONTENT,0,0);
    WIN32_FIND_DATAW item;
    HANDLE find=FindFirstFileW(query,&item);
    if (find==INVALID_HANDLE_VALUE) return;
    do {
        if (!!(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==!!dirs && wcscmp(item.cFileName,L"."))
            SendMessageW(c,LB_ADDSTRING,0,(LPARAM)item.cFileName);
    } while (FindNextFileW(find,&item));
    FindClose(find);
}
#else
int vc_picture(HWND,const wchar_t *,int);
#endif
static void cycle_data(HWND c,PCWSTR text,int next) {
    wchar_t buf[1024],*ctx=NULL,*records[512],caption[1080];
    wcscpy_s(buf,1024,text); int count=0;
    for (wchar_t *p=wcstok_s(buf,L"|",&ctx);p && count<512;p=wcstok_s(NULL,L"|",&ctx))
        records[count++]=p;
    if (!count) return;
    int i=(ui_index(c)+next)%count;
    SetPropW(c,L"VCIndex",(HANDLE)(INT_PTR)i);
    swprintf_s(caption,1080,L"%d / %d    %s   ›",i+1,count,records[i]); SetWindowTextW(c,caption);
}
static void control_style(const Item *i,PCWSTR *cls,DWORD *style) {
    switch(i->kind) {
    case Frame: *style=BS_GROUPBOX|WS_CLIPSIBLINGS; break;
    case Timer: *cls=L"STATIC"; *style=0; break;
    case HScrollBar: case VScrollBar:
        *cls=L"SCROLLBAR"; *style|=i->kind==HScrollBar?SBS_HORZ:SBS_VERT; break;
    case DriveListBox: *cls=L"COMBOBOX"; *style|=CBS_DROPDOWNLIST|WS_VSCROLL; break;
    case DirListBox: case FileListBox:
        *cls=L"LISTBOX"; *style|=LBS_NOTIFY|WS_VSCROLL|LBS_NOINTEGRALHEIGHT|LBS_SORT; break;
    case ActiveX: *cls=L"STATIC"; *style=SS_CENTER|SS_CENTERIMAGE|WS_CLIPCHILDREN|WS_TABSTOP; break;
    case OLE: LoadLibraryW(L"Msftedit.dll"); *cls=L"RICHEDIT50W"; *style|=WS_BORDER|ES_MULTILINE|WS_VSCROLL; break;
    case Data: *style|=BS_OWNERDRAW; break;
    default: *cls=L"STATIC"; *style=SS_OWNERDRAW|SS_NOTIFY;
    }
}
static void init_extra(HWND w,HWND c,const Item *i,size_t j) {
    switch (i->kind) {
    case Timer: SetTimer(w,100+j,max(10,_wtoi(i->text)),NULL); break;
    case Frame: SetWindowPos(c,HWND_BOTTOM,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE); break;
    case PictureBox: case Image: if (*i->text || i->image) vc_picture(c,i->text,i->image); break;
    case HScrollBar: case VScrollBar:
        SetScrollRange(c,SB_CTL,0,100,FALSE); ui_position(c,_wtoi(i->text)); break;
    case DriveListBox: {
        wchar_t drives[256];
        DWORD n=GetLogicalDriveStringsW(256,drives);
        if (n && n<256) for (wchar_t *p=drives;*p;p+=wcslen(p)+1)
            SendMessageW(c,CB_ADDSTRING,0,(LPARAM)p);
        SendMessageW(c,CB_SETCURSEL,0,0); break;
    }
    case DirListBox: case FileListBox: ui_directory(c,i->text,i->kind==DirListBox); break;
    case Data: if (wcsncmp(i->text,L"sqlite:",7)) cycle_data(c,i->text,0); break;
    case OLE: SendMessageW(c,EM_SETEVENTMASK,0,ENM_CHANGE); break;
    }
}
static int extra_event(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int id=msg==WM_TIMER?(int)wp:GetDlgCtrlID((HWND)lp);
    if (id<100 || id>=100+(int)_countof(items)) return 0;
    const Item *i=&items[id-100];
    if (msg==WM_TIMER) {
        if (i->kind!=Timer || !IsWindowVisible(w) || !IsWindowEnabled(control(i))) return 0;
    } else {
        HWND c=(HWND)lp;
        int v=ui_value(c);
        switch (LOWORD(wp)) {
        case SB_LINEUP: v--; break;
        case SB_LINEDOWN: v++; break;
        case SB_PAGEUP: v-=10; break;
        case SB_PAGEDOWN: v+=10; break;
        case SB_THUMBPOSITION: case SB_THUMBTRACK: v=HIWORD(wp); break;
        case SB_TOP: v=0; break;
        case SB_BOTTOM: v=100; break;
        default: return 1;
        }
        ui_position(c,v);
    }
    if (i->click) i->click(&form);
    return 1;
}
static int draw_extra(DRAWITEMSTRUCT *d) {
    if (d->CtlType!=ODT_STATIC || d->CtlID<100 || d->CtlID-100>=_countof(items)) return 0;
    const Item *i=&items[d->CtlID-100];
    HDC dc=d->hDC;
    int saved=SaveDC(dc),x=d->rcItem.right,y=d->rcItem.bottom;
    FillRect(dc,&d->rcItem,surface); SelectObject(dc,GetStockObject(DC_PEN)); SetDCPenColor(dc,ink_of(d->hwndItem,fg));
    SelectObject(dc,GetStockObject(NULL_BRUSH));
    if (i->kind==Line) { MoveToEx(dc,0,0,NULL); LineTo(dc,x,y); }
    else if (i->kind==Shape && !_wcsicmp(i->text,L"Ellipse")) Ellipse(dc,0,0,x,y);
    else {
        HBITMAP bitmap=GetPropW(d->hwndItem,L"VCImage");
        if (bitmap) {
            BITMAP bm; GetObjectW(bitmap,sizeof bm,&bm);
            HDC mem=CreateCompatibleDC(dc); HGDIOBJ old=SelectObject(mem,bitmap);
            if(GetPropW(d->hwndItem,L"VCAlpha"))
                AlphaBlend(dc,0,0,x,y,mem,0,0,bm.bmWidth,bm.bmHeight,(BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
            else {
                SetStretchBltMode(dc,HALFTONE); SetBrushOrgEx(dc,0,0,NULL);
                StretchBlt(dc,0,0,x,y,mem,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
            }
            SelectObject(mem,old); DeleteDC(mem);
        }
        if (i->kind!=Image) Rectangle(dc,0,0,x,y);
    }
    RestoreDC(dc,saved); return 1;
}
