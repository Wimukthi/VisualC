/* Picture files: shown on the form, chosen in the Properties window, and
   turned into the icon of a program. */
static IWICImagingFactory *imaging(void) {
    static IWICImagingFactory *factory;
    if(!factory) CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&factory);
    return factory;
}
/* The pixels of a file, four bytes each. A limit keeps the proportions and
   makes the longer side that long. Zero keeps the size. */
static BYTE *picture_bits(PCWSTR file,UINT limit,const GUID *format,UINT *w,UINT *h) {
    IWICImagingFactory *f=imaging(); IWICBitmapDecoder *reader=NULL; IWICBitmapFrameDecode *best=NULL; IWICBitmapScaler *scaler=NULL; IWICFormatConverter *pixels=NULL;
    BYTE *bits=NULL; UINT frames=0,bw=0,bh=0;
    if(!f || FAILED(f->lpVtbl->CreateDecoderFromFilename(f,file,NULL,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&reader))) return NULL;
    /* An icon holds several sizes. Take the largest. */
    reader->lpVtbl->GetFrameCount(reader,&frames);
    for(UINT i=0;i<min(frames,40);i++) {
        IWICBitmapFrameDecode *one=NULL; UINT a=0,b=0;
        if(FAILED(reader->lpVtbl->GetFrame(reader,i,&one))) continue;
        one->lpVtbl->GetSize(one,&a,&b);
        if(!best || a>bw) { if(best) best->lpVtbl->Release(best); best=one; bw=a; bh=b; } else one->lpVtbl->Release(one);
    }
    if(best && bw && bh && bw<=16384 && bh<=16384) {
        IWICBitmapSource *from=(IWICBitmapSource *)best; *w=bw; *h=bh;
        if(limit) { UINT longer=max(bw,bh); *w=max(1,(UINT)MulDiv((int)bw,(int)limit,(int)longer)); *h=max(1,(UINT)MulDiv((int)bh,(int)limit,(int)longer)); }
        if(SUCCEEDED(f->lpVtbl->CreateFormatConverter(f,&pixels)) && SUCCEEDED(pixels->lpVtbl->Initialize(pixels,from,format,WICBitmapDitherTypeNone,NULL,0,WICBitmapPaletteTypeCustom))) {
            from=(IWICBitmapSource *)pixels;
            if((*w!=bw || *h!=bh) && SUCCEEDED(f->lpVtbl->CreateBitmapScaler(f,&scaler)) && SUCCEEDED(scaler->lpVtbl->Initialize(scaler,from,*w,*h,WICBitmapInterpolationModeFant))) from=(IWICBitmapSource *)scaler;
            size_t size=(size_t)*w**h*4; bits=(from==(IWICBitmapSource *)pixels && (*w!=bw || *h!=bh))?NULL:malloc(size);
            if(bits && FAILED(from->lpVtbl->CopyPixels(from,NULL,*w*4,(UINT)size,bits))) { free(bits); bits=NULL; }
        }
    }
    if(scaler) scaler->lpVtbl->Release(scaler);
    if(pixels) pixels->lpVtbl->Release(pixels);
    if(best) best->lpVtbl->Release(best);
    reader->lpVtbl->Release(reader); return bits;
}
/* The designer keeps the last few pictures it has shown. */
typedef struct { wchar_t file[MAX_PATH]; FILETIME stamp; HBITMAP bitmap; int w,h; ULONGLONG used; } Shown;
static Shown shownPictures[24];
static const Shown *shown_picture(PCWSTR name) {
    wchar_t file[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA info; static ULONGLONG clock; Shown *s=shownPictures;
    if(!image_path(file,name) || !GetFileAttributesExW(file,GetFileExInfoStandard,&info)) return NULL;
    for(int i=0;i<(int)_countof(shownPictures);i++) {
        Shown *p=shownPictures+i;
        if(!_wcsicmp(p->file,file) && !CompareFileTime(&p->stamp,&info.ftLastWriteTime)) { p->used=++clock; return p->bitmap?p:NULL; }
        if(p->used<s->used) s=p;
    }
    DeleteObject(s->bitmap); *s=(Shown){.stamp=info.ftLastWriteTime,.used=++clock}; wcscpy(s->file,file);
    UINT w,h; BYTE *bits=picture_bits(file,0,&GUID_WICPixelFormat32bppPBGRA,&w,&h); void *to=NULL;
    if(bits) {
        BITMAPINFO bi={0}; bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),(LONG)w,-(LONG)h,1,32,BI_RGB};
        s->bitmap=CreateDIBSection(NULL,&bi,DIB_RGB_COLORS,&to,NULL,0); s->w=(int)w; s->h=(int)h;
        if(s->bitmap) memcpy(to,bits,(size_t)w*h*4);
        free(bits);
    }
    return s->bitmap?s:NULL;
}
/* fit works like the Size mode property. Places are in design units. */
static void show_picture(HDC dc,const Shown *s,int fit,int x,int y,int w,int h) {
    int l=dip(x),t=dip(y),r=dip(x+w),b=dip(y+h),sw=r-l,sh=b-t,saved=SaveDC(dc); IntersectClipRect(dc,l,t,r,b);
    if(fit==1) { int a=MulDiv(sh,s->w,s->h); if(a>sw) { a=sw; sh=MulDiv(sw,s->h,s->w); } sw=a; }
    else if(fit) { sw=dip(z(s->w)); sh=dip(z(s->h)); }
    if(fit==1 || fit==2) { l=(l+r-sw)/2; t=(t+b-sh)/2; }
    HDC mem=CreateCompatibleDC(dc); HGDIOBJ old=SelectObject(mem,s->bitmap);
    AlphaBlend(dc,l,t,max(1,sw),max(1,sh),mem,0,0,s->w,s->h,(BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
    SelectObject(mem,old); DeleteDC(mem); RestoreDC(dc,saved);
}
static BYTE *png_of(const BYTE *bits,UINT n,DWORD *size) {
    IWICImagingFactory *f=imaging(); IStream *memory=NULL; IWICBitmapEncoder *out=NULL; IWICBitmapFrameEncode *page=NULL; BYTE *png=NULL; GUID format=GUID_WICPixelFormat32bppBGRA;
    if(FAILED(CreateStreamOnHGlobal(NULL,TRUE,&memory))) return NULL;
    int ok=SUCCEEDED(f->lpVtbl->CreateEncoder(f,&GUID_ContainerFormatPng,NULL,&out)) && SUCCEEDED(out->lpVtbl->Initialize(out,memory,WICBitmapEncoderNoCache)) &&
        SUCCEEDED(out->lpVtbl->CreateNewFrame(out,&page,NULL)) && SUCCEEDED(page->lpVtbl->Initialize(page,NULL)) && SUCCEEDED(page->lpVtbl->SetSize(page,n,n)) &&
        SUCCEEDED(page->lpVtbl->SetPixelFormat(page,&format)) && SUCCEEDED(page->lpVtbl->WritePixels(page,n,n*4,n*n*4,(BYTE *)bits)) &&
        SUCCEEDED(page->lpVtbl->Commit(page)) && SUCCEEDED(out->lpVtbl->Commit(out));
    HGLOBAL data; STATSTG stat;
    if(ok && SUCCEEDED(memory->lpVtbl->Stat(memory,&stat,STATFLAG_NONAME)) && SUCCEEDED(GetHGlobalFromStream(memory,&data)) && (png=malloc(stat.cbSize.LowPart))!=NULL) {
        *size=stat.cbSize.LowPart; memcpy(png,GlobalLock(data),*size); GlobalUnlock(data);
    }
    if(page) page->lpVtbl->Release(page);
    if(out) out->lpVtbl->Release(out);
    memory->lpVtbl->Release(memory); return png;
}
/* Windows wants an .ico file with every size it may need. */
static int write_icon(PCWSTR to,PCWSTR from) {
    FILE *f=_wfopen(from,L"rb"); if(!f) return 0;
    BYTE head[4]={9}; size_t got=fread(head,1,4,f); fclose(f);
    if(got==4 && !head[0] && !head[1] && head[2]==1 && !head[3]) return CopyFileW(from,to,FALSE) && SetFileAttributesW(to,FILE_ATTRIBUTE_NORMAL);
    static const UINT sizes[]={16,20,24,32,48,64,256}; enum { N=7 }; BYTE *parts[N]={0}; DWORD length[N]={0},at=6+16*N; int ok=1;
    for(int i=0;i<N && ok;i++) {
        UINT n=sizes[i],w,h; BYTE *bits=picture_bits(from,n,&GUID_WICPixelFormat32bppBGRA,&w,&h),*square=bits?calloc((size_t)n*n,4):NULL;
        if(square) for(UINT y=0;y<h;y++) memcpy(square+((size_t)(y+(n-h)/2)*n+(n-w)/2)*4,bits+(size_t)y*w*4,(size_t)w*4);
        if(!square) ok=0;
        else if(n==256) parts[i]=png_of(square,n,length+i);
        else {
            /* A bitmap from the bottom up, followed by an empty mask. */
            DWORD mask=(n+31)/32*4*n; length[i]=40+n*n*4+mask; parts[i]=calloc(length[i],1);
            if(parts[i]) { *(BITMAPINFOHEADER *)(void *)parts[i]=(BITMAPINFOHEADER){.biSize=40,.biWidth=(LONG)n,.biHeight=(LONG)(2*n),.biPlanes=1,.biBitCount=32}; for(UINT y=0;y<n;y++) memcpy(parts[i]+40+(size_t)y*n*4,square+(size_t)(n-1-y)*n*4,(size_t)n*4); }
        }
        free(bits); free(square); ok=ok && parts[i];
    }
    f=ok?_wfopen(to,L"wb"):NULL;
    if(f) {
        WORD start[3]={0,1,N}; fwrite(start,2,3,f);
        for(int i=0;i<N;i++) { BYTE n=(BYTE)sizes[i]; BYTE row[4]={n,n,0,0}; WORD planes[2]={1,32}; DWORD where[2]={length[i],at}; fwrite(row,1,4,f); fwrite(planes,2,2,f); fwrite(where,4,2,f); at+=length[i]; }
        for(int i=0;i<N;i++) fwrite(parts[i],1,length[i],f);
        ok=!ferror(f); if(fclose(f)) ok=0;
    }
    for(int i=0;i<N;i++) free(parts[i]);
    return f && ok;
}
/* The icon of a form for the build. It keeps the time of the original, so an
   unchanged file is not converted again. */
static int snapshot_icon(PCWSTR dir,const Design *page) {
    wchar_t file[MAX_PATH],dest[220]; WIN32_FILE_ATTRIBUTE_DATA a,b; swprintf_s(dest,220,L"%s\\icon.ico",dir);
    int old=GetFileAttributesExW(dest,GetFileExInfoStandard,&b);
    if(!*page->icon) { if(old) { DeleteFileW(dest); identical=0; } return 1; }
    if(!image_path(file,page->icon) || !GetFileAttributesExW(file,GetFileExInfoStandard,&a)) return 0;
    wchar_t mark[220],was[MAX_PATH+4]=L""; swprintf_s(mark,220,L"%s\\icon.txt",dir);
    FILE *f=_wfopen(mark,L"rb"); if(f) { size_t n=fread(was,2,MAX_PATH,f); was[n]=0; fclose(f); }
    if(old && !wcscmp(was,file) && !CompareFileTime(&a.ftLastWriteTime,&b.ftLastWriteTime)) return 1;
    identical=0; if(!write_icon(dest,file)) return 0;
    HANDLE h=CreateFileW(dest,FILE_WRITE_ATTRIBUTES,0,NULL,OPEN_EXISTING,0,NULL); if(h!=INVALID_HANDLE_VALUE) { SetFileTime(h,NULL,NULL,&a.ftLastWriteTime); CloseHandle(h); }
    f=_wfopen(mark,L"wb"); if(f) { fwrite(file,2,wcslen(file),f); fclose(f); }
    return 1;
}
/* A picture below the project folder is named from there, so the project can
   move to another place. */
static int pick_picture(wchar_t *out,int room,int icon) {
    wchar_t file[MAX_PATH]=L"",folder[MAX_PATH]=L""; OPENFILENAMEW of={sizeof of};
    int inside=project_folder(folder); of.hwndOwner=frame; of.lpstrFile=file; of.nMaxFile=MAX_PATH; of.lpstrInitialDir=inside?folder:NULL;
    of.lpstrFilter=icon?L"Icons and pictures\0*.ico;*.png;*.jpg;*.jpeg;*.bmp;*.gif\0":L"Pictures\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.ico;*.tif;*.tiff\0"; of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&of)) return 0;
    size_t n=wcslen(folder); PCWSTR use=inside && !_wcsnicmp(file,folder,n) && file[n]=='\\'?file+n+1:file;
    if((int)wcslen(use)>=room) { note(L"The path of this file is too long. Copy the file into the project folder."); return 0; }
    wcscpy_s(out,(size_t)room,use); return 1;
}
