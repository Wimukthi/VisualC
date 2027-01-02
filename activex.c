/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Native OLE hosting through the Windows ATL host API. No design-time activation. */
#define UNICODE
#define COBJMACROS
#include <windows.h>
#include <ocidl.h>
#include <stdio.h>
#pragma comment(lib,"oleaut32.lib")
#pragma comment(lib,"uuid.lib")
typedef struct {
    IDispatch sink;
    LONG refs;
    IID events;
    IConnectionPoint *connection;
    DWORD cookie;
    IDispatch *object;
    HWND host;
    DISPID lastEvent;
} Site;
static Site *site(HWND w) { return GetPropW(w,L"VisualC.ActiveX"); }
static HRESULT STDMETHODCALLTYPE query(IDispatch *self,REFIID iid,void **out) {
    Site *s=(Site *)self;
    *out=NULL;
    if (!IsEqualIID(iid,&IID_IUnknown) && !IsEqualIID(iid,&IID_IDispatch) && !IsEqualIID(iid,&s->events))
        return E_NOINTERFACE;
    *out=self; IDispatch_AddRef(self); return S_OK;
}
static ULONG STDMETHODCALLTYPE retain(IDispatch *self) { return InterlockedIncrement(&((Site *)self)->refs); }
static ULONG STDMETHODCALLTYPE drop(IDispatch *self) {
    ULONG refs=InterlockedDecrement(&((Site *)self)->refs);
    if (!refs) free(self);
    return refs;
}
static HRESULT STDMETHODCALLTYPE count_info(IDispatch *s,UINT *n) { (void)s; *n=0; return S_OK; }
static HRESULT STDMETHODCALLTYPE info(IDispatch *s,UINT i,LCID l,ITypeInfo **t) {
    (void)s;(void)i;(void)l;(void)t;return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE names(IDispatch *s,REFIID iid,LPOLESTR *n,UINT count,LCID l,DISPID *p) {
    (void)s;(void)iid;(void)n;(void)count;(void)l;(void)p;return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE event(IDispatch *self,DISPID id,REFIID iid,LCID l,WORD flags,
    DISPPARAMS *args,VARIANT *result,EXCEPINFO *ex,UINT *error) {
    (void)iid;(void)l;(void)flags;(void)args;(void)result;(void)ex;(void)error;
    Site *s=(Site *)self;
    if (s->host) PostMessageW(GetParent(s->host),WM_APP+71,(WPARAM)id,(LPARAM)s->host);
    return S_OK;
}
static IDispatchVtbl dispatchTable={query,retain,drop,count_info,info,names,event};
static void advise(Site *s) {
    IProvideClassInfo2 *type=NULL; IConnectionPointContainer *container=NULL;
    if (FAILED(IDispatch_QueryInterface(s->object,&IID_IProvideClassInfo2,(void **)&type))) return;
    HRESULT hr=IProvideClassInfo2_GetGUID(type,GUIDKIND_DEFAULT_SOURCE_DISP_IID,&s->events);
    IProvideClassInfo2_Release(type);
    if (FAILED(hr) || FAILED(IDispatch_QueryInterface(s->object,&IID_IConnectionPointContainer,(void **)&container))) return;
    if (SUCCEEDED(IConnectionPointContainer_FindConnectionPoint(container,&s->events,&s->connection)))
        IConnectionPoint_Advise(s->connection,(IUnknown *)&s->sink,&s->cookie);
    IConnectionPointContainer_Release(container);
}
void vc_ax_close(HWND w) {
    Site *s=RemovePropW(w,L"VisualC.ActiveX");
    if (!s) return;
    s->host=NULL;
    if (s->connection) {
        if (s->cookie) IConnectionPoint_Unadvise(s->connection,s->cookie);
        IConnectionPoint_Release(s->connection);
    }
    IDispatch_Release(s->object); drop(&s->sink);
}
void vc_ax_open(HWND w,PCWSTR progid) {
    typedef HRESULT (WINAPI *CreateControl)(LPCOLESTR,HWND,IStream *,IUnknown **,IUnknown **,REFIID,IUnknown *);
    typedef BOOL (WINAPI *InitHost)(void);
    static HMODULE module;
    if (!module) module=LoadLibraryExW(L"atl.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    HRESULT hr=REGDB_E_CLASSNOTREG;
    CLSID cls; wchar_t id[64];
    if (!*progid) { SetWindowTextW(w,L"Set ActiveX ProgID"); return; }
    if (!module) goto failed;
    FARPROC fp=GetProcAddress(module,"AtlAxWinInit"); InitHost init;
    memcpy(&init,&fp,sizeof init);
    fp=GetProcAddress(module,"AtlAxCreateControlEx"); CreateControl create;
    memcpy(&create,&fp,sizeof create);
    if (!init || !create || !init()) goto failed;
    if (*progid=='{') hr=CLSIDFromString(progid,&cls);
    else {
        if (progid[wcsspn(progid,L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ._0123456789")]) goto failed;
        hr=CLSIDFromProgIDEx(progid,&cls);
    }
    if (FAILED(hr) || !StringFromGUID2(&cls,id,64)) goto failed;
    IUnknown *unknown=NULL;
    hr=create(id,w,NULL,NULL,&unknown,&IID_NULL,NULL);
    if (FAILED(hr) || !unknown) goto failed;
    Site *s=calloc(1,sizeof *s);
    hr=s?IUnknown_QueryInterface(unknown,&IID_IDispatch,(void **)&s->object):E_OUTOFMEMORY;
    IUnknown_Release(unknown);
    if (FAILED(hr)) { free(s); goto failed; }
    s->refs=1; s->host=w; s->sink.lpVtbl=&dispatchTable;
    if (!SetPropW(w,L"VisualC.ActiveX",s)) { IDispatch_Release(s->object); free(s); return; }
    advise(s); return;
failed:
    {
        wchar_t msg[100]; swprintf_s(msg,100,L"ActiveX unavailable (0x%08X)",(unsigned)hr); SetWindowTextW(w,msg);
    }
}
void vc_ax_notify(HWND w,LONG eventId) { Site *s=site(w); if (s) s->lastEvent=eventId; }
long ui_ax_event(HWND w) { Site *s=site(w); return s?s->lastEvent:DISPID_UNKNOWN; }
void *ui_ax_dispatch(HWND w) { Site *s=site(w); return s?s->object:NULL; }
static int invoke(HWND w,PCWSTR name,WORD kind,PCWSTR value,PWSTR output,int size) {
    Site *s=site(w);
    if (!s || !name) return 0;
    DISPID id,named=DISPID_PROPERTYPUT; LPOLESTR member=(LPOLESTR)name;
    if (FAILED(IDispatch_GetIDsOfNames(s->object,&IID_NULL,&member,1,LOCALE_USER_DEFAULT,&id))) return 0;
    DISPPARAMS p={0}; VARIANT arg,result;
    VariantInit(&arg); VariantInit(&result);
    if (value) {
        V_VT(&arg)=VT_BSTR; V_BSTR(&arg)=SysAllocString(value);
        if (!V_BSTR(&arg)) return 0;
        p.cArgs=1; p.rgvarg=&arg;
    }
    if (kind==DISPATCH_PROPERTYPUT) { p.cNamedArgs=1; p.rgdispidNamedArgs=&named; }
    HRESULT hr=IDispatch_Invoke(s->object,id,&IID_NULL,LOCALE_USER_DEFAULT,kind,&p,&result,NULL,NULL);
    if (SUCCEEDED(hr) && output) {
        hr=VariantChangeType(&result,&result,0,VT_BSTR);
        if (SUCCEEDED(hr) && (size<=0 || SysStringLen(V_BSTR(&result))>=(unsigned)size)) hr=E_INVALIDARG;
        if (SUCCEEDED(hr)) wcscpy_s(output,size,V_BSTR(&result)?V_BSTR(&result):L"");
    }
    VariantClear(&arg); VariantClear(&result); return SUCCEEDED(hr);
}
int ui_ax_get(HWND w,PCWSTR name,PWSTR out,int size) { return out && invoke(w,name,DISPATCH_PROPERTYGET,NULL,out,size); }
int ui_ax_set(HWND w,PCWSTR name,PCWSTR value) { return invoke(w,name,DISPATCH_PROPERTYPUT,value,NULL,0); }
int ui_ax_call(HWND w,PCWSTR name,PCWSTR value) { return invoke(w,name,DISPATCH_METHOD,value,NULL,0); }
