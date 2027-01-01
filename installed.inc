/* Installed executables live in read-only Program Files. Seed a per-version
   build tree for each user. Never replace work in the user's examples. */
#include <shlobj.h>
#include "version.h"
#pragma comment(lib,"shell32.lib")
static int copy_inputs(PCWSTR from,PCWSTR to,int depth) {
    wchar_t pattern[MAX_PATH],src[MAX_PATH],dest[MAX_PATH];
    if(depth>3 || wcslen(from)>MAX_PATH-5) return 0;
    swprintf_s(pattern,MAX_PATH,L"%s\\*",from);
    WIN32_FIND_DATAW data;
    HANDLE dir=FindFirstFileW(pattern,&data);
    if(dir==INVALID_HANDLE_VALUE) return 0;
    int ok=1;
    do {
        PCWSTR name=data.cFileName;
        if(name[0]=='.' || (data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if(wcslen(from)+wcslen(name)+2>MAX_PATH || wcslen(to)+wcslen(name)+2>MAX_PATH) { ok=0; break; }
        swprintf_s(src,MAX_PATH,L"%s\\%s",from,name); swprintf_s(dest,MAX_PATH,L"%s\\%s",to,name);
        if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) {
            if(!depth && (!_wcsicmp(name,L"build") || !_wcsicmp(name,L"docs") || !_wcsicmp(name,L"unins"))) continue;
            if(!CreateDirectoryW(dest,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) { ok=0; break; }
            if(!copy_inputs(src,dest,depth+1)) { ok=0; break; }
        } else {
            PCWSTR ext=wcsrchr(name,'.');
            if(!ext || !_wcsicmp(ext,L".exe") || !_wcsicmp(ext,L".dll") || !_wcsicmp(ext,L".dat") || !_wcsicmp(ext,L".marker")) continue;
            if(!CopyFileW(src,dest,TRUE) && GetLastError()!=ERROR_FILE_EXISTS) { ok=0; break; }
        }
    } while(FindNextFileW(dir,&data));
    FindClose(dir); return ok;
}
static int prepare_root(PCWSTR root,PCWSTR args) {
    if(!SetCurrentDirectoryW(root)) return 0;
    if(GetFileAttributesW(L"installed.marker")==INVALID_FILE_ATTRIBUTES) return 1;
    wchar_t local[MAX_PATH],dest[MAX_PATH];
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,NULL,SHGFP_TYPE_CURRENT,local)) ||
        wcslen(local)>MAX_PATH-110) return 0;
    swprintf_s(dest,MAX_PATH,L"%s\\VisualC\\%s",local,VC_VERSION_W);
    if(!wcscmp(args,L"--self-test") || !wcscmp(args,L"--visual-test") || !wcscmp(args,L"--semantic-test"))
        swprintf_s(dest,MAX_PATH,L"%s\\VisualC\\tests\\%lu",local,GetCurrentProcessId());
    int rc=SHCreateDirectoryExW(NULL,dest,NULL);
    if(rc!=ERROR_SUCCESS && rc!=ERROR_ALREADY_EXISTS) return 0;
    if(!SetCurrentDirectoryW(dest)) return 0;
    if(GetFileAttributesW(L"build\\ready")==INVALID_FILE_ATTRIBUTES) {
        if(!copy_inputs(root,dest,0)) return 0;
        if(!CreateDirectoryW(L"build",NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return 0;
        FILE *tools=_wfopen(L"build\\compiler.path",L"wb");
        if(!tools) return 0;
        fprintf(tools,"%ls\\build\\compiler\n",root);
        if(fclose(tools)) return 0;
        FILE *location=_wfopen(L"build\\install.path",L"wb");
        if(!location) return 0;
        fwrite(root,sizeof(wchar_t),wcslen(root)+1,location);
        if(fclose(location)) return 0;
        HANDLE marker=CreateFileW(L"build\\ready",GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
        if(marker==INVALID_HANDLE_VALUE) return 0;
        CloseHandle(marker);
    }
    return 1;
}
