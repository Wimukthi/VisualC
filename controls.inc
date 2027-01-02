/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Additional standard controls. Data is a lightweight in-memory record navigator. */
#include <richedit.h>
#if !defined(VC_FORM) || VC_FORM==1
int ui_value(UiControl c) { return (int)SendMessageW(c,SBM_GETPOS,0,0); }
void ui_position(UiControl c,int v) { SendMessageW(c,SBM_SETPOS,(WPARAM)v,TRUE); }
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
    HANDLE old=RemovePropW(c,L"VCImage"); RemovePropW(c,L"VCDrawn");
    if(old) DeleteObject(old);
    SetPropW(c,L"VCImage",bitmap); SetPropW(c,L"VCAlpha",(HANDLE)(INT_PTR)!opaque);
    InvalidateRect(c,NULL,TRUE); return 1;
}
int ui_picture(UiControl c,const wchar_t *path) { return vc_picture(c,path,0); }
/* The place of a picture in the list that Windows keeps, plus one. Programs
   and shortcuts have their own picture, everything else goes by its ending. */
static int icon_number(const wchar_t *path,DWORD attributes) {
    /* The way up would show the picture of a whole drive. */
    const wchar_t *tail=wcsrchr(path,L'\\'); if(tail && !wcscmp(tail,L"\\..")) path=L"folder";
    SHFILEINFOW info={0}; const wchar_t *dot=wcsrchr(path,L'.'); int own=!attributes;
    if(dot && !(attributes&FILE_ATTRIBUTE_DIRECTORY)) own|=!_wcsicmp(dot,L".exe") || !_wcsicmp(dot,L".lnk") || !_wcsicmp(dot,L".ico");
    return SHGetFileInfoW(path,attributes,&info,sizeof info,SHGFI_SYSICONINDEX|SHGFI_SMALLICON|(own?0:SHGFI_USEFILEATTRIBUTES))?info.iIcon+1:0;
}
void vc_drives(UiControl c) {
    wchar_t drives[256]; DWORD n=GetLogicalDriveStringsW(256,drives);
    if(n && n<256) for(wchar_t *p=drives;*p;p+=wcslen(p)+1) {
        LRESULT at=SendMessageW(c,CB_ADDSTRING,0,(LPARAM)p);
        if(at>=0 && GetPropW(c,L"VCIcons")) SendMessageW(c,CB_SETITEMDATA,(WPARAM)at,icon_number(p,0));
    }
    SendMessageW(c,CB_SETCURSEL,0,0);
}
void ui_directory(UiControl c,const wchar_t *path,int dirs) {
    wchar_t query[512],full[800];
    if (wcslen(path)>480) return;
    int icons=GetPropW(c,L"VCIcons")!=NULL; const wchar_t *slash=wcsrchr(path,L'\\'),*other=wcsrchr(path,L'/');
    if(other>slash) slash=other;
    int folder=dirs?(int)wcslen(path):slash?(int)(slash-path):0;
    swprintf_s(query,512,dirs?L"%s\\*":L"%s",path);
    SendMessageW(c,LB_RESETCONTENT,0,0);
    WIN32_FIND_DATAW item;
    HANDLE find=FindFirstFileW(query,&item);
    if (find==INVALID_HANDLE_VALUE) return;
    do {
        if (!!(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==!!dirs && wcscmp(item.cFileName,L"."))
        {
            LRESULT at=SendMessageW(c,LB_ADDSTRING,0,(LPARAM)item.cFileName);
            if(icons && at>=0) {
                swprintf_s(full,800,folder?L"%.*s\\%s":L"%.*s%s",folder,path,item.cFileName);
                SendMessageW(c,LB_SETITEMDATA,(WPARAM)at,icon_number(full,dirs?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL));
            }
        }
    } while (FindNextFileW(find,&item));
    FindClose(find);
}
#else
int vc_picture(HWND,const wchar_t *,int);
void vc_drives(UiControl);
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
    case DriveListBox: *cls=L"COMBOBOX"; *style|=CBS_DROPDOWNLIST|WS_VSCROLL|(i->style&P_PLAIN?0:CBS_OWNERDRAWFIXED|CBS_HASSTRINGS); break;
    case DirListBox: case FileListBox:
        *cls=L"LISTBOX"; *style|=LBS_NOTIFY|WS_VSCROLL|LBS_NOINTEGRALHEIGHT|LBS_SORT|(i->style&P_MANY?LBS_EXTENDEDSEL:0); break;
    case ActiveX: *cls=L"STATIC"; *style=SS_CENTER|SS_CENTERIMAGE|WS_CLIPCHILDREN|WS_TABSTOP; break;
    case OLE: LoadLibraryW(L"Msftedit.dll"); *cls=L"RICHEDIT50W"; *style|=WS_BORDER|ES_MULTILINE|WS_VSCROLL; break;
    case Data: *style|=BS_OWNERDRAW; break;
    case ListView: *cls=WC_LISTVIEWW; *style|=LVS_REPORT|LVS_SHOWSELALWAYS|WS_BORDER|(i->style&P_MANY?0:LVS_SINGLESEL)|(i->columns?0:LVS_NOCOLUMNHEADER); break;
    case TreeView: *cls=WC_TREEVIEWW; *style|=TVS_HASBUTTONS|TVS_SHOWSELALWAYS|TVS_FULLROWSELECT|TVS_LINESATROOT|WS_BORDER; break;
    case RichTextBox: LoadLibraryW(L"Msftedit.dll"); *cls=L"RICHEDIT50W"; *style|=WS_BORDER|ES_MULTILINE|ES_WANTRETURN|ES_AUTOVSCROLL|ES_NOHIDESEL|WS_VSCROLL; break;
    case ProgressBar: case StatusBar: *cls=L"VisualC.Widget"; *style=0; break;
    case TabControl: *cls=L"VisualC.Widget"; *style|=WS_CLIPSIBLINGS; break;
    case Slider: case NumberBox: case DatePicker: case Calendar: case LinkLabel: *cls=L"VisualC.Widget"; break;
    default: *cls=L"STATIC"; *style=SS_OWNERDRAW|SS_NOTIFY;
    }
}
static void init_extra(HWND w,HWND c,const Item *i,size_t j) {
    switch (i->kind) {
    case Timer: SetTimer(w,100+j,max(10,_wtoi(i->text)),NULL); break;
    case Frame: SetWindowPos(c,HWND_BOTTOM,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE); break;
    case PictureBox: case Image: if (*i->text || i->image) vc_picture(c,i->text,i->image); break;
    case HScrollBar: case VScrollBar:
        SetScrollRange(c,SB_CTL,i->low,max(i->low,i->high?i->high:100),FALSE); ui_position(c,_wtoi(i->text)); break;
    case DriveListBox: vc_drives(c); break;
    case DirListBox: case FileListBox: ui_directory(c,i->text,i->kind==DirListBox); break;
    case Data: if (wcsncmp(i->text,L"sqlite:",7)) cycle_data(c,i->text,0); break;
    case RichTextBox: case OLE: SendMessageW(c,EM_SETEVENTMASK,0,ENM_CHANGE); break;
    }
#ifdef VC_WIDGETS
    if(i->kind>=TabControl) {
        WidgetInfo info={i->kind-TabControl,i->low,i->high,i->step,i->jump,i->pick,i->align,(i->style&P_MANY)!=0,(i->style&P_SORTED)!=0,(i->style&P_SHOW)!=0,(i->style&P_BUSY)!=0,i->text,i->columns,i->link,i->cue};
        SetPropW(c,L"VCWidth",(HANDLE)(INT_PTR)i->w); vc_widget_open(c,&info);
    }
#endif
}
/* Draws a picture from the list that Windows keeps and returns the room it
   took. Larger screens use the larger pictures. */
static int vc_icon(HDC dc,int number,int x,int y,int height,int size) {
    static const GUID list={0x46EB5926,0x582E,0x4017,{0x9F,0xDF,0xE8,0x99,0x8D,0xAA,0x09,0x50}};
    HIMAGELIST images=NULL; if(number<1) return 0;
    if(FAILED(SHGetImageList(size<=16?SHIL_SMALL:size<=32?SHIL_LARGE:SHIL_EXTRALARGE,&list,(void **)&images)) || !images) return 0;
    HICON icon=ImageList_GetIcon(images,number-1,ILD_TRANSPARENT); if(!icon) return 0;
    DrawIconEx(dc,x,y+(height-size)/2,icon,size,size,0,NULL,DI_NORMAL); DestroyIcon(icon); return size+size*3/8;
}
static int extra_event(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int id=msg==WM_TIMER?(int)wp:GetDlgCtrlID((HWND)lp);
    if (id<100 || id>=100+(int)_countof(items)) return 0;
    const Item *i=&items[id-100];
    if (msg==WM_TIMER) {
        if (i->kind!=Timer || !IsWindowVisible(w) || !IsWindowEnabled(control(i))) return 0;
    } else {
        HWND c=(HWND)lp;
        int v=ui_value(c),step=i->step?i->step:1,jump=i->jump?i->jump:10;
        SCROLLINFO info={sizeof info,SIF_RANGE|SIF_TRACKPOS}; GetScrollInfo(c,SB_CTL,&info);
        switch (LOWORD(wp)) {
        case SB_LINEUP: v-=step; break;
        case SB_LINEDOWN: v+=step; break;
        case SB_PAGEUP: v-=jump; break;
        case SB_PAGEDOWN: v+=jump; break;
        case SB_THUMBPOSITION: case SB_THUMBTRACK: v=info.nTrackPos; break;
        case SB_TOP: v=info.nMin; break;
        case SB_BOTTOM: v=info.nMax; break;
        default: return 1;
        }
        ui_position(c,max(info.nMin,min(v,info.nMax)));
    }
    if (i->click) i->click(&form);
    return 1;
}
static int draw_extra(DRAWITEMSTRUCT *d) {
    if(d->CtlType==ODT_COMBOBOX) {
        /* A row of the open drive list. */
        wchar_t s[300]=L""; int on=(d->itemState&ODS_SELECTED)!=0,saved_=SaveDC(d->hDC); RECT r=d->rcItem;
        SetDCBrushColor(d->hDC,on?(highContrast?GetSysColor(COLOR_HIGHLIGHT):RGB(26,104,213)):back_of(d->hwndItem,field)); FillRect(d->hDC,&r,GetStockObject(DC_BRUSH));
        if((int)d->itemID>=0 && SendMessageW(d->hwndItem,CB_GETLBTEXTLEN,d->itemID,0)<300) SendMessageW(d->hwndItem,CB_GETLBTEXT,d->itemID,(LPARAM)s);
        r.left+=px(7); r.left+=vc_icon(d->hDC,(int)d->itemData,r.left,r.top,r.bottom-r.top,px(16));
        SetBkMode(d->hDC,TRANSPARENT); SetTextColor(d->hDC,on?(highContrast?GetSysColor(COLOR_HIGHLIGHTTEXT):RGB(255,255,255)):ink_of(d->hwndItem,fg));
        DrawTextW(d->hDC,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX); RestoreDC(d->hDC,saved_); return 1;
    }
    if (d->CtlType!=ODT_STATIC || d->CtlID<100 || d->CtlID-100>=_countof(items)) return 0;
    const Item *i=&items[d->CtlID-100];
    HDC dc=d->hDC;
    int saved=SaveDC(dc),x=d->rcItem.right,y=d->rcItem.bottom;
    int plain=i->kind==Line || i->kind==Shape,behind=highContrast?0:(int)(INT_PTR)GetPropW(d->hwndItem,L"VCBack");
    int rgb=(int)(INT_PTR)GetPropW(d->hwndItem,L"VCColor"),width=max(1,px(i->pen?i->pen:1)),half=width/2;
    SetDCBrushColor(dc,plain || !behind?bg:stored(behind)); if(!GetPropW(d->hwndItem,L"VCDrawn")) FillRect(dc,&d->rcItem,GetStockObject(DC_BRUSH));
    COLORREF tone=rgb && IsWindowEnabled(d->hwndItem)?stored(rgb):plain?fg:ink_of(d->hwndItem,fg),inside=i->kind==Shape && behind?stored(behind):NO_FILL;
    if (i->kind==Line) {
        if(i->slope<2) {
            float m=width/2.f; Spot p[2]={{m,i->slope?y-m:m},{x-m,i->slope?m:y-m}}; smooth_line(dc,p,2,(float)width,tone,0);
        } else {
            RECT r=i->slope==2?(RECT){0,y/2-half,x,y/2-half+width}:(RECT){x/2-half,0,x/2-half+width,y};
            SetDCBrushColor(dc,tone); FillRect(dc,&r,GetStockObject(DC_BRUSH));
        }
    }
    else if (i->kind==Shape && !_wcsicmp(i->text,L"Ellipse")) smooth_oval(dc,0,0,x,y,inside,tone,width);
    else if (i->kind==Shape && !_wcsicmp(i->text,L"Rounded")) smooth_round(dc,0,0,x,y,px(20),inside,tone,width);
    else {
        HBITMAP bitmap=GetPropW(d->hwndItem,L"VCImage");
        if (bitmap) {
            BITMAP bm; GetObjectW(bitmap,sizeof bm,&bm);
            HDC mem=CreateCompatibleDC(dc); HGDIOBJ old=SelectObject(mem,bitmap);
            /* Where the picture goes. Anything outside the control is cut off. */
            int left=0,top=0,w=x,h=y;
            if(i->fit==1) {
                w=MulDiv(y,bm.bmWidth,bm.bmHeight); h=y;
                if(w>x) { w=x; h=MulDiv(x,bm.bmHeight,bm.bmWidth); }
            } else if(i->fit) { w=px(bm.bmWidth); h=px(bm.bmHeight); }
            w=max(1,w); h=max(1,h);
            if(i->fit==1 || i->fit==2) { left=(x-w)/2; top=(y-h)/2; }
            if(GetPropW(d->hwndItem,L"VCAlpha"))
                AlphaBlend(dc,left,top,w,h,mem,0,0,bm.bmWidth,bm.bmHeight,(BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
            else {
                SetStretchBltMode(dc,HALFTONE); SetBrushOrgEx(dc,0,0,NULL);
                StretchBlt(dc,left,top,w,h,mem,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
            }
            SelectObject(mem,old); DeleteDC(mem);
        }
        if (i->kind!=Image) smooth_round(dc,0,0,x,y,0,inside,tone,width);
    }
    RestoreDC(dc,saved); return 1;
}
