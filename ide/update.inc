/* GitHub Release metadata is fixed-format ASCII. No executable path or command
   line is accepted from the network. Windows verifies HTTPS certificates. */
#include <winhttp.h>
#include <bcrypt.h>
#pragma comment(lib,"winhttp.lib")
#pragma comment(lib,"bcrypt.lib")
#include "update_key.h"
#include "signature.inc"
#define UPDATE_READY (WM_APP+44)
typedef struct {
    int manual,download,major,minor,patch;
    char digest[65];
    wchar_t file[MAX_PATH];
    HANDLE held;
} Update;
static Update *updating;
static int parse_update(Update *u,const char *data) {
    char extra;
    if(sscanf(data,"%4d.%4d.%4d %64[0123456789abcdef] %c",&u->major,&u->minor,&u->patch,u->digest,&extra)!=4 ||
        u->major<0 || u->minor<0 || u->patch<0 || strlen(u->digest)!=64) return -1;
    int current[]={VC_VERSION_NUM};
    if(u->major!=current[0]) return u->major>current[0];
    if(u->minor!=current[1]) return u->minor>current[1];
    return u->patch>current[2];
}
/* A build with a release key accepts only releases signed with it. */
static int parse_signed(Update *u,const char *data,const BYTE *key) {
    char version[24],digest[65],signature[129],extra,line[100];
    if(sscanf(data,"%23[0-9.] %64[0123456789abcdef] %128[0123456789abcdef] %c",version,digest,signature,&extra)!=3 ||
       !verify_release(key,version,digest,signature)) return -1;
    sprintf(line,"%s %s",version,digest);
    return parse_update(u,line);
}
static int fetch_release(Update *u) {
    int result=-1;
    HINTERNET httpSession=WinHttpOpen(L"VisualC/" VC_VERSION_W,WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,NULL,NULL,0);
    HINTERNET host=NULL,req=NULL;
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    wchar_t urlPath[220];
    HANDLE out=INVALID_HANDLE_VALUE;
    if(!httpSession) return -1;
    WinHttpSetTimeouts(httpSession,6000,8000,10000,30000);
    host=WinHttpConnect(httpSession,L"github.com",INTERNET_DEFAULT_HTTPS_PORT,0);
    if(!host) goto done;
    if(u->download)
        swprintf_s(urlPath,220,L"/Wimukthi/VisualC/releases/download/v%d.%d.%d/VisualC-Setup-x64.exe",u->major,u->minor,u->patch);
    else swprintf_s(urlPath,220,L"/Wimukthi/VisualC/releases/latest/download/VisualC.%s",has_key(updateKey)?L"signed":L"update");
    req=WinHttpOpenRequest(host,L"GET",urlPath,NULL,NULL,NULL,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH);
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP,status=0,size=sizeof status;
    if(!req || !WinHttpSetOption(req,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy) ||
       !WinHttpSendRequest(req,NULL,0,NULL,0,0,0) || !WinHttpReceiveResponse(req,NULL) ||
       !WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&status,&size,NULL) || status!=200) goto done;
    if(u->download) {
        wchar_t temp[MAX_PATH]; unsigned long long nonce;
        DWORD len=GetTempPathW(MAX_PATH,temp);
        if(!len || len>MAX_PATH-48 || BCryptGenRandom(NULL,(PUCHAR)&nonce,sizeof nonce,BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0) goto done;
        swprintf_s(u->file,MAX_PATH,L"%sVisualC-%016llx.exe",temp,nonce);
        out=CreateFileW(u->file,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(out==INVALID_HANDLE_VALUE) { *u->file=0; goto done; }
    }
    char meta[320]={0}; BYTE buffer[65536]; DWORD total=0;
    for(;;) {
        DWORD count=0,written=0;
        if(!WinHttpReadData(req,buffer,sizeof buffer,&count)) goto done;
        if(!count) break;
        if(u->download) {
            if(total+count>128u*1024*1024 || !WriteFile(out,buffer,count,&written,NULL) || written!=count) goto done;
        } else {
            if(total+count>=sizeof meta || memchr(buffer,0,count)) goto done;
            memcpy(meta+total,buffer,count);
        }
        total+=count;
    }
    if(!u->download) { result=has_key(updateKey)?parse_signed(u,meta,updateKey):parse_update(u,meta); goto done; }
    CloseHandle(out); out=INVALID_HANDLE_VALUE;
    u->held=CreateFileW(u->file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(u->held==INVALID_HANDLE_VALUE || BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0 ||
       BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)<0) goto done;
    for(;;) {
        DWORD count=0;
        if(!ReadFile(u->held,buffer,sizeof buffer,&count,NULL)) goto done;
        if(!count) break;
        if(BCryptHashData(hash,buffer,count,0)<0) goto done;
    }
    BYTE digest[32]; char hex[65];
    if(BCryptFinishHash(hash,digest,sizeof digest,0)<0) goto done;
    for(int i=0;i<32;i++) sprintf(hex+i*2,"%02x",digest[i]);
    if(total && !strcmp(hex,u->digest)) result=2;
done:
    if(out!=INVALID_HANDLE_VALUE) CloseHandle(out);
    if(hash) BCryptDestroyHash(hash);
    if(alg) BCryptCloseAlgorithmProvider(alg,0);
    if(req) WinHttpCloseHandle(req);
    if(host) WinHttpCloseHandle(host);
    WinHttpCloseHandle(httpSession);
    return result;
}
static DWORD WINAPI update_worker(void *arg) {
    Update *u=arg;
    int result=fetch_release(u);
    PostMessageW(frame,UPDATE_READY,(WPARAM)result,(LPARAM)u);
    return 0;
}
static int start_request(Update *u) {
    HANDLE thread=CreateThread(NULL,0,update_worker,u,0,NULL);
    if(!thread) return 0;
    CloseHandle(thread); updating=u; return 1;
}
static void check_updates(int manual) {
    if(updating) { if(manual) note(L"Update request already in progress"); return; }
    Update *u=calloc(1,sizeof *u);
    if(!u) return;
    u->manual=manual;
    if(!start_request(u)) { free(u); note(L"Cannot start the update check"); }
    else if(manual) note(L"Checking GitHub Releases…");
}
static void update_result(int result,Update *u) {
    int launched=0;
    if(result==1) {
        wchar_t text[210];
        swprintf_s(text,210,L"VisualC %d.%d.%d is available. Download and verify the x64 installer from GitHub?",u->major,u->minor,u->patch);
        if(vc_message(frame,text,L"VisualC update",MB_YESNO)==IDYES) {
            u->download=u->manual=1;
            if(start_request(u)) { note(L"Downloading and verifying the installer…"); return; }
            result=-1;
        }
    } else if(result==2) {
        if(!job && !debugging() && !running() && vc_message(frame,L"The installer matches the release SHA-256. Close VisualC and start setup for all users?",L"Install update",MB_YESNO)==IDYES && can_close(app)) {
            SHELLEXECUTEINFOW exec={sizeof exec};
            exec.fMask=SEE_MASK_NOASYNC; exec.hwnd=frame; exec.lpVerb=L"runas"; exec.lpFile=u->file; exec.nShow=SW_SHOWNORMAL;
            launched=ShellExecuteExW(&exec);
            if(launched) { workspace_settings(1); DestroyWindow(frame); }
            else result=-1;
        } else if(job || debugging() || running()) note(L"Stop builds and running apps, then check again.");
    } else if(!result && u->manual) vc_message(frame,L"You have the current version of VisualC.",L"Updates",MB_OK);
    if(result<0 && u->manual) vc_message(frame,L"Update failed or canceled. Check the connection and the release files on GitHub.",L"Updates",MB_OK);
    if(u->held && u->held!=INVALID_HANDLE_VALUE) CloseHandle(u->held);
    if(!launched && *u->file) DeleteFileW(u->file);
    if(!launched && u->manual) note(L"Ready");
    updating=NULL; free(u);
}
