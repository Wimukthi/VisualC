/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* The functions behind winservice.h. Added only to service projects. The
   build writes service_name.h with the name from Project Properties. */
#define UNICODE
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "service_name.h"
#include "winservice.h"

extern void (*vc_idle)(void);
static HANDLE stopping;
static SERVICE_STATUS_HANDLE manager;
static SERVICE_STATUS status={SERVICE_WIN32_OWN_PROCESS,SERVICE_START_PENDING,0,NO_ERROR,0,0,10000};
static const wchar_t logKey[]=L"SYSTEM\\CurrentControlSet\\Services\\EventLog\\Application\\" VC_SERVICE;

/* A console shows any text. Redirected output is UTF-8. */
static void say(const wchar_t *text) {
    HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE); DWORD mode,done; char bytes[4096];
    if(GetConsoleMode(out,&mode)) { WriteConsoleW(out,text,(DWORD)wcslen(text),&done,NULL); return; }
    int n=WideCharToMultiByte(CP_UTF8,0,text,-1,bytes,sizeof bytes,NULL,NULL);
    if(n>1) WriteFile(out,bytes,(DWORD)n-1,&done,NULL);
}
static int fail(const wchar_t *what) {
    DWORD code=GetLastError(); wchar_t reason[300]=L"",line[500];
    if(code==ERROR_ACCESS_DENIED) wcscpy(reason,L"Windows refused access. Open the terminal with \"Run as administrator\" and try again.\r\n");
    else if(code==ERROR_SERVICE_DOES_NOT_EXIST) wcscpy(reason,L"The service is not installed.\r\n");
    else if(code==ERROR_SERVICE_EXISTS) wcscpy(reason,L"The service is already installed.\r\n");
    else FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,NULL,code,0,reason,300,NULL);
    _snwprintf(line,500,L"%ls: %ls",what,reason); line[499]=0;
    say(line); return 1;
}
int ServiceTesting(void) { return !manager; }
int ServiceWait(double seconds) {
    /* Text from the built-in functions lasts until the next wait. */
    if(vc_idle) vc_idle();
    DWORD ms=!(seconds>0)?0:seconds>4000000?4000000000u:(DWORD)(seconds*1000);
    return WaitForSingleObject(stopping,ms)==WAIT_TIMEOUT;
}
static void record(const wchar_t *text,WORD type) {
    if(!text) text=L"";
    if(ServiceTesting()) {
        SYSTEMTIME t; wchar_t stamp[40]; GetLocalTime(&t);
        swprintf(stamp,40,L"%02d:%02d:%02d  %ls",t.wHour,t.wMinute,t.wSecond,type==EVENTLOG_ERROR_TYPE?L"ERROR  ":L"");
        say(stamp); say(text); say(L"\r\n"); return;
    }
    HANDLE log=RegisterEventSourceW(NULL,VC_SERVICE);
    if(!log) return;
    /* One entry holds a little under 32,000 characters. */
    wchar_t *brief=wcslen(text)>31000?_wcsdup(text):NULL;
    if(brief) brief[31000]=0;
    const wchar_t *lines[]={brief?brief:text};
    ReportEventW(log,type,0,1,NULL,1,0,lines,NULL);
    free(brief); DeregisterEventSource(log);
}
void ServiceLog(const wchar_t *text) { record(text,EVENTLOG_INFORMATION_TYPE); }
void ServiceError(const wchar_t *text) { record(text,EVENTLOG_ERROR_TYPE); }

static void report(DWORD state) {
    status.dwCurrentState=state;
    status.dwControlsAccepted=state==SERVICE_RUNNING?SERVICE_ACCEPT_STOP|SERVICE_ACCEPT_SHUTDOWN:0;
    status.dwWaitHint=state==SERVICE_RUNNING || state==SERVICE_STOPPED?0:10000;
    SetServiceStatus(manager,&status);
}
static DWORD WINAPI control(DWORD code,DWORD type,void *data,void *context) {
    (void)type; (void)data; (void)context;
    if(code==SERVICE_CONTROL_STOP || code==SERVICE_CONTROL_SHUTDOWN) { report(SERVICE_STOP_PENDING); SetEvent(stopping); return NO_ERROR; }
    return code==SERVICE_CONTROL_INTERROGATE?NO_ERROR:ERROR_CALL_NOT_IMPLEMENTED;
}
static void WINAPI service_main(DWORD count,wchar_t **words) {
    (void)count; (void)words;
    manager=RegisterServiceCtrlHandlerExW(VC_SERVICE,control,NULL);
    if(!manager) return;
    report(SERVICE_RUNNING);
    Service_Run();
    report(SERVICE_STOPPED);
}
static BOOL WINAPI console_event(DWORD event) {
    SetEvent(stopping);
    /* Windows ends the process as soon as a closing window is answered. */
    if(event!=CTRL_C_EVENT && event!=CTRL_BREAK_EVENT) Sleep(4000);
    return TRUE;
}
static int install(void) {
    wchar_t file[MAX_PATH],command[MAX_PATH+2]; int result=1;
    DWORD n=GetModuleFileNameW(NULL,file,MAX_PATH);
    if(!n || n>=MAX_PATH) { say(L"The path of the program is too long.\r\n"); return 1; }
    /* Quotes keep Windows from trying shorter paths that contain a space. */
    swprintf(command,MAX_PATH+2,L"\"%ls\"",file);
    SC_HANDLE all=OpenSCManagerW(NULL,NULL,SC_MANAGER_CREATE_SERVICE);
    if(!all) return fail(L"Cannot install " VC_SERVICE);
    /* LocalService has few rights, which limits what a mistake can damage. */
    SC_HANDLE one=CreateServiceW(all,VC_SERVICE,VC_SERVICE,SERVICE_ALL_ACCESS,SERVICE_WIN32_OWN_PROCESS,SERVICE_AUTO_START,
        SERVICE_ERROR_NORMAL,command,NULL,NULL,NULL,L"NT AUTHORITY\\LocalService",NULL);
    if(!one) fail(L"Cannot install " VC_SERVICE);
    else {
        static const wchar_t messages[]=L"%SystemRoot%\\System32\\EventCreate.exe"; DWORD kinds=7;
        RegSetKeyValueW(HKEY_LOCAL_MACHINE,logKey,L"EventMessageFile",REG_EXPAND_SZ,messages,sizeof messages);
        RegSetKeyValueW(HKEY_LOCAL_MACHINE,logKey,L"TypesSupported",REG_DWORD,&kinds,sizeof kinds);
        say(L"Installed " VC_SERVICE L". It starts together with Windows. Keep the program where it is now:\r\n  "); say(file);
        say(L"\r\nTo start it right away, run the program with the word start.\r\n");
        CloseServiceHandle(one); result=0;
    }
    CloseServiceHandle(all); return result;
}
static int wait_for(SC_HANDLE one,DWORD state) {
    SERVICE_STATUS now={0};
    for(int i=0;i<150 && QueryServiceStatus(one,&now);i++) {
        if(now.dwCurrentState==state) return 1;
        if(state==SERVICE_RUNNING && now.dwCurrentState==SERVICE_STOPPED) return 0;
        Sleep(200);
    }
    return 0;
}
static int manage(int action) { /* 1 starts, 2 stops and 3 removes. */
    static const wchar_t *const what[]={L"",L"Cannot start " VC_SERVICE,L"Cannot stop " VC_SERVICE,L"Cannot uninstall " VC_SERVICE};
    SC_HANDLE all=OpenSCManagerW(NULL,NULL,SC_MANAGER_CONNECT);
    if(!all) return fail(what[action]);
    SC_HANDLE one=OpenServiceW(all,VC_SERVICE,SERVICE_QUERY_STATUS|(action==1?SERVICE_START:action==2?SERVICE_STOP:SERVICE_STOP|DELETE));
    SERVICE_STATUS now; int result=0;
    if(!one) result=fail(what[action]);
    else if(action==1) {
        if(!StartServiceW(one,0,NULL)) result=fail(what[1]);
        else if(!wait_for(one,SERVICE_RUNNING)) { say(VC_SERVICE L" ended right after the start. The Windows event log may say why.\r\n"); result=1; }
        else say(VC_SERVICE L" is running. Its messages are in the event log under Windows Logs, Application.\r\n");
    } else {
        int asked=ControlService(one,SERVICE_CONTROL_STOP,&now);
        if(!asked && (action==2 || GetLastError()!=ERROR_SERVICE_NOT_ACTIVE)) result=fail(what[action]);
        else if(asked && !wait_for(one,SERVICE_STOPPED)) { say(VC_SERVICE L" did not stop within 30 seconds.\r\n"); result=1; }
        else if(action==2) say(VC_SERVICE L" has stopped.\r\n");
        else if(!DeleteService(one)) result=fail(what[3]);
        else { RegDeleteTreeW(HKEY_LOCAL_MACHINE,logKey); say(VC_SERVICE L" is removed from Windows.\r\n"); }
    }
    if(one) CloseServiceHandle(one);
    CloseServiceHandle(all); return result;
}
int wmain(int count,wchar_t **words) {
    stopping=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!stopping) return 1;
    if(count>1) {
        const wchar_t *word=words[1];
        if(!_wcsicmp(word,L"install")) return install();
        if(!_wcsicmp(word,L"start")) return manage(1);
        if(!_wcsicmp(word,L"stop")) return manage(2);
        if(!_wcsicmp(word,L"uninstall")) return manage(3);
        say(L"Use one of these words: install, start, stop, uninstall. Without a word the service runs as a test.\r\n");
        return 2;
    }
    static wchar_t name[]=VC_SERVICE;
    SERVICE_TABLE_ENTRYW table[]={{name,service_main},{NULL,NULL}};
    if(StartServiceCtrlDispatcherW(table)) return 0;
    if(GetLastError()!=ERROR_FAILED_SERVICE_CONTROLLER_CONNECT) return fail(L"Cannot run " VC_SERVICE);
    /* A parent can pass on that Ctrl+C is ignored. */
    SetConsoleCtrlHandler(NULL,FALSE); SetConsoleCtrlHandler(console_event,TRUE);
    say(L"Testing " VC_SERVICE L". Press Ctrl+C to stop.\r\n\r\n");
    Service_Run();
    say(L"\r\n" VC_SERVICE L" has stopped.\r\n");
    return 0;
}
