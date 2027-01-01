// Offline PNG to multi-resolution ICO packer. Each frame is a compressed PNG.
#define COBJMACROS
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <wincodec.h>
#include <stdio.h>

#define CHECK(expr) do { HRESULT hr_=(expr); if (FAILED(hr_)) { \
    fprintf(stderr,"WIC error %08lx at line %d\n",hr_,__LINE__); return 1; } } while (0)
typedef struct { BYTE width,height,colors,reserved; WORD planes,bits; DWORD length,offset; } Entry;
_Static_assert(sizeof(Entry)==16,"ICO directory");
static const UINT sizes[]={16,20,24,28,32,36,40,48,64,72,96,128,256};

int main(void) {
    IWICImagingFactory *factory;
    IWICBitmapDecoder *decoder;
    IWICBitmapFrameDecode *source;
    IWICBitmapSource *pixels;
    IWICBitmap *cached;
    CHECK(CoInitializeEx(NULL,COINIT_APARTMENTTHREADED));
    CHECK(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,
                           &IID_IWICImagingFactory,(void **)&factory));
    CHECK(IWICImagingFactory_CreateDecoderFromFilename(factory,L"assets\\VisualC.png",NULL,
          GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder));
    CHECK(IWICBitmapDecoder_GetFrame(decoder,0,&source));
    CHECK(WICConvertBitmapSource(&GUID_WICPixelFormat32bppPBGRA,(IWICBitmapSource *)source,&pixels));
    CHECK(IWICImagingFactory_CreateBitmapFromSource(factory,pixels,WICBitmapCacheOnLoad,&cached));
    WORD header[]={0,1,ARRAYSIZE(sizes)};
    Entry entries[ARRAYSIZE(sizes)]={0};
    FILE *out=fopen("assets/VisualC.ico","wb");
    if (!out || fwrite(header,sizeof header,1,out)!=1 || fwrite(entries,sizeof entries,1,out)!=1) return 1;
    for (UINT i=0;i<ARRAYSIZE(sizes);i++) {
        UINT n=sizes[i];
        IWICBitmapScaler *scale;
        IWICBitmapEncoder *encoder;
        IWICBitmapFrameEncode *frame;
        IStream *stream;
        HGLOBAL mem;
        STATSTG stat;
        WICPixelFormatGUID fmt=GUID_WICPixelFormat32bppBGRA;
        CHECK(IWICImagingFactory_CreateBitmapScaler(factory,&scale));
        CHECK(IWICBitmapScaler_Initialize(scale,(IWICBitmapSource *)cached,n,n,WICBitmapInterpolationModeFant));
        CHECK(CreateStreamOnHGlobal(NULL,TRUE,&stream));
        CHECK(IWICImagingFactory_CreateEncoder(factory,&GUID_ContainerFormatPng,NULL,&encoder));
        CHECK(IWICBitmapEncoder_Initialize(encoder,stream,WICBitmapEncoderNoCache));
        CHECK(IWICBitmapEncoder_CreateNewFrame(encoder,&frame,NULL));
        CHECK(IWICBitmapFrameEncode_Initialize(frame,NULL));
        CHECK(IWICBitmapFrameEncode_SetSize(frame,n,n));
        CHECK(IWICBitmapFrameEncode_SetPixelFormat(frame,&fmt));
        CHECK(IWICBitmapFrameEncode_WriteSource(frame,(IWICBitmapSource *)scale,NULL));
        CHECK(IWICBitmapFrameEncode_Commit(frame));
        CHECK(IWICBitmapEncoder_Commit(encoder));
        CHECK(IStream_Stat(stream,&stat,STATFLAG_NONAME));
        CHECK(GetHGlobalFromStream(stream,&mem));
        entries[i]=(Entry){(BYTE)n,(BYTE)n,0,0,1,32,stat.cbSize.LowPart,(DWORD)ftell(out)};
        void *buffer=GlobalLock(mem);
        if (!buffer || fwrite(buffer,entries[i].length,1,out)!=1) return 1;
        GlobalUnlock(mem);
        IWICBitmapFrameEncode_Release(frame);
        IWICBitmapEncoder_Release(encoder);
        IStream_Release(stream);
        IWICBitmapScaler_Release(scale);
    }
    if (fseek(out,sizeof header,SEEK_SET) || fwrite(entries,sizeof entries,1,out)!=1 || fclose(out)) return 1;
    IWICBitmap_Release(cached);
    IWICBitmapSource_Release(pixels);
    IWICBitmapFrameDecode_Release(source);
    IWICBitmapDecoder_Release(decoder);
    IWICImagingFactory_Release(factory);
    CoUninitialize();
    return 0;
}
