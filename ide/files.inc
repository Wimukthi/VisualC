/* Files that belong to a project, and what happens to them on disk. */
static void release_extras(Extra *list,int count) {
    for(int i=0;i<count;i++) free(list[i].text);
    free(list);
}
static int flush_extra(void) {
    if(extraActive<0 || !wcscmp(extras[extraActive].text,source[2])) return 1;
    wchar_t *copy=_wcsdup(source[2]);
    if(!copy) return 0;
    free(extras[extraActive].text); extras[extraActive].text=copy; extraRevision++;
    return 1;
}
/* Names stay in the project folder. Reserve the generated header names. */
static int valid_extra(PCWSTR name) {
    size_t n=wcslen(name);
    if(n<3 || n>60 || name[wcsspn(name,L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.")]) return 0;
    PCWSTR dot=wcschr(name,'.');
    if(!dot || dot==name || wcschr(dot+1,'.') || (_wcsicmp(dot,L".c") && _wcsicmp(dot,L".h"))) return 0;
    wchar_t stem[64]; wcscpy(stem,name); stem[dot-name]=0;
    /* Generated sources use these names in the same build folder. */
    if(!_wcsicmp(stem,L"forms") || ((!_wcsnicmp(stem,L"form",4) || !_wcsnicmp(stem,L"runtime",7)) && iswdigit(stem[wcslen(stem)-1]))) return 0;
    return valid_export(stem) && _wcsicmp(name,L"ui.h") && _wcsicmp(name,L"vc.h") && _wcsicmp(name,L"vc.c") && _wcsicmp(name,L"state.h");
}
/* Forms come first with three files each, then the additional sources and
   last the project file. Programs without windows have no form to save. */
static int project_files(void) { return 3*forms+extraCount+1; }
static int unused_file(int j) { return settings.kind && !j; }
static int extra_path(wchar_t *dest,PCWSTR base,PCWSTR name) {
    PCWSTR slash=wcsrchr(base,L'\\');
    size_t n=slash?(size_t)(slash+1-base):0;
    if(n+wcslen(name)>=MAX_PATH) return 0;
    wmemcpy(dest,base,n); wcscpy(dest+n,name); return 1;
}
static int project_name(wchar_t *dest,PCWSTR base,int j) {
    if(j==3*forms+extraCount) { if(wcslen(base)>=MAX_PATH) return 0; wcscpy(dest,base); return 1; }
    if(j>=3*forms) return extra_path(dest,base,extras[j-3*forms].name);
    return file_for(dest,base,j/3,j%3);
}
static PCWSTR savingAs=L""; /* The project file being written. */
static PCWSTR project_text(int j) {
    if(j==3*forms+extraCount) return project_source(savingAs);
    if(j>=3*forms) return extras[j-3*forms].text;
    return j%3?pages[j/3].code[j%3-1]:page_text(&pages[j/3].layout,0);
}
static int load_extras(PCWSTR base,PCWSTR listed,Extra **list,int *count) {
    wchar_t names[_countof(parsedFiles)],file[MAX_PATH],*ctx;
    wcscpy(names,listed);
    for(wchar_t *name=wcstok_s(names,L"|",&ctx);name;name=wcstok_s(NULL,L"|",&ctx)) {
        if(!valid_extra(name) || *count>=255 || !extra_path(file,base,name)) return 0;
        wchar_t *text=read_text(file); if(!text) return 0;
        Extra *more=realloc(*list,((size_t)*count+1)*sizeof *more);
        if(!more) { free(text); return 0; }
        *list=more; more+=*count;
        wcscpy(more->name,name); more->open=0;
        more->text=text;
        (*count)++;
    }
    return 1;
}
/* A file that already holds the text keeps its timestamp. */
static char *slurp_file(PCWSTR name,size_t *size) {
    FILE *f=_wfopen(name,L"rb");
    if(!f) return NULL;
    _fseeki64(f,0,SEEK_END); long long n=_ftelli64(f); rewind(f);
    char *data=n>=0 && n<256*1024*1024?malloc((size_t)n+1):NULL;
    if(data) { *size=fread(data,1,(size_t)n,f); data[*size]=0; }
    fclose(f); return data;
}
static int file_matches(PCWSTR name,PCWSTR text) {
    size_t size=0; char *disk=slurp_file(name,&size);
    if(!disk) return 0;
    int len=WideCharToMultiByte(CP_UTF8,0,text,-1,NULL,0,NULL,NULL),same=0;
    char *bytes=(size_t)len==size+1?malloc(len):NULL;
    if(bytes) {
        WideCharToMultiByte(CP_UTF8,0,text,-1,bytes,len,NULL,NULL);
        same=!memcmp(bytes,disk,size); free(bytes);
    }
    free(disk); return same;
}
/* Sync clients and virus scanners hold a new file for a moment. Give them
   about half a second before treating a move as failed. */
static int move_file(PCWSTR from,PCWSTR to,DWORD flags) {
    for(int i=0;;i++) {
        if(MoveFileExW(from,to,flags|MOVEFILE_WRITE_THROUGH)) return 1;
        DWORD error=GetLastError();
        if(i>=12 || (error!=ERROR_SHARING_VIOLATION && error!=ERROR_ACCESS_DENIED && error!=ERROR_LOCK_VIOLATION)) return 0;
        Sleep(40);
    }
}
static int rollbackFailed; /* Backups remain beside the project. */
/* All files change together or none do. Write every new version first, then
   swap them in while the previous versions wait under a backup name. Any
   failure puts the previous files back. */
static int write_project(PCWSTR base) {
    enum { STAGED=1, KEPT=2, PLACED=4, ROOM=MAX_PATH+24 };
    int count=project_files(),ok=0;
    unsigned char *state=calloc(count,1);
    wchar_t dest[MAX_PATH],tmp[ROOM],bak[ROOM];
    unsigned id=GetCurrentProcessId();
    rollbackFailed=0; savingAs=base;
    if(!state) return 0;
#define NAMES(j) (project_name(dest,base,j) && swprintf_s(tmp,ROOM,L"%s.tmp%u",dest,id)>0 && swprintf_s(bak,ROOM,L"%s.bak%u",dest,id)>0)
    for(int j=0;j<count;j++) {
        if(unused_file(j)) continue;
        PCWSTR text=project_text(j);
        if(!text || !NAMES(j)) goto done;
        if(file_matches(dest,text)) continue;
        state[j]=STAGED;
        if(!write_file(tmp,text)) goto done;
    }
    for(int j=0;j<count;j++) if(state[j] && NAMES(j)) {
        if(GetFileAttributesW(dest)!=INVALID_FILE_ATTRIBUTES) {
            if(!move_file(dest,bak,MOVEFILE_REPLACE_EXISTING)) goto done;
            state[j]|=KEPT;
        }
        if(!move_file(tmp,dest,0)) goto done;
        state[j]|=PLACED;
    }
    ok=1;
done:
    for(int j=0;j<count;j++) if(state[j] && NAMES(j)) {
        if(ok) { if(state[j]&KEPT) DeleteFileW(bak); continue; }
        if(state[j]&KEPT) rollbackFailed|=!move_file(bak,dest,MOVEFILE_REPLACE_EXISTING);
        else if(state[j]&PLACED) DeleteFileW(dest);
        if(!(state[j]&PLACED)) DeleteFileW(tmp);
    }
#undef NAMES
    free(state); return ok;
}
/* Remember what this window last read or wrote. Sync clients can touch the
   time of an unchanged file, so compare the contents as well. */
typedef struct { wchar_t name[MAX_PATH]; FILETIME time; unsigned long long sum; int form; } DiskFile;
static DiskFile *disk;
static int diskCount;
static unsigned long long file_sum(PCWSTR name) {
    size_t n=0; char *data=slurp_file(name,&n);
    unsigned long long h=14695981039346656037ull;
    if(data) for(size_t i=0;i<n;i++) h=(h^(unsigned char)data[i])*1099511628211ull;
    free(data); return h;
}
static void remember_disk(PCWSTR base) {
    free(disk); disk=NULL; diskCount=0;
    if(!base || !(disk=calloc(project_files(),sizeof *disk))) return;
    for(int j=0;j<project_files();j++) {
        DiskFile *d=disk+diskCount;
        WIN32_FILE_ATTRIBUTE_DATA data;
        if(unused_file(j) || !project_name(d->name,base,j) || !GetFileAttributesExW(d->name,GetFileExInfoStandard,&data)) continue;
        d->time=data.ftLastWriteTime; d->sum=file_sum(d->name); d->form=j<3*forms; diskCount++;
    }
}
/* The files of removed forms go with the next save. */
static void delete_removed(PCWSTR base) {
    wchar_t name[MAX_PATH];
    for(int i=0;i<diskCount;i++) {
        int used=!disk[i].form;
        for(int j=0;j<project_files() && !used;j++) used=!unused_file(j) && project_name(name,base,j) && !_wcsicmp(name,disk[i].name);
        if(!used) DeleteFileW(disk[i].name);
    }
}
static int disk_changed(wchar_t *which) {
    for(int i=0;i<diskCount;i++) {
        WIN32_FILE_ATTRIBUTE_DATA data;
        if(!GetFileAttributesExW(disk[i].name,GetFileExInfoStandard,&data) ||
           !CompareFileTime(&disk[i].time,&data.ftLastWriteTime) || file_sum(disk[i].name)==disk[i].sum) continue;
        wcscpy(which,disk[i].name); return 1;
    }
    return 0;
}
/* Saved applications run in their own folder, so relative pictures and
   databases resolve the same way as after exporting beside the project. */
static int project_folder(wchar_t *dir) {
    if(!*path || hostFile>=0) return 0;
    DWORD n=GetFullPathNameW(path,MAX_PATH,dir,NULL);
    wchar_t *slash=n && n<MAX_PATH?wcsrchr(dir,L'\\'):NULL;
    if(!slash) return 0;
    slash[slash==dir+2]=0; return 1;
}
static int image_path(wchar_t *dest,PCWSTR name) {
    wchar_t folder[MAX_PATH];
    if(!*name) return 0;
    int absolute=*name=='\\' || (*name && name[1]==':');
    if(absolute || !project_folder(folder)) wcscpy_s(dest,MAX_PATH,name);
    else if(wcslen(folder)+wcslen(name)+2>MAX_PATH) return 0;
    else swprintf_s(dest,MAX_PATH,L"%s\\%s",folder,name);
    DWORD attr=GetFileAttributesW(dest);
    return attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY);
}
static int snapshot(PCWSTR name,PCWSTR text);
static int identical;
static int snapshot_extras(PCWSTR dir) {
    wchar_t file[260]; WIN32_FIND_DATAW item;
    CreateDirectoryW(dir,NULL);
    swprintf_s(file,260,L"%s\\*.?",dir);
    HANDLE find=FindFirstFileW(file,&item);
    if(find!=INVALID_HANDLE_VALUE) {
        do {
            int i=0;
            if(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
            while(i<extraCount && _wcsicmp(extras[i].name,item.cFileName)) i++;
            if(i==extraCount) { swprintf_s(file,260,L"%s\\%s",dir,item.cFileName); DeleteFileW(file); identical=0; }
        } while(FindNextFileW(find,&item));
        FindClose(find);
    }
    for(int i=0;i<extraCount;i++) {
        swprintf_s(file,260,L"%s\\%s",dir,extras[i].name);
        if(!snapshot(file,extras[i].text)) return 0;
    }
    return 1;
}
static void open_extra(int i) {
    capture_source();
    if(i<0 || i>=extraCount || !flush_extra()) return;
    if(i!=extraActive) {
        extraActive=i; set_source_text(2,extras[i].text);
        reset_editor(); editorStale[2]=1; view=0;
    }
    set_view(3);
}
/* Add an existing file from the project folder, or start a new one. */
static int add_extra(PCWSTR name) {
    wchar_t *copy=NULL,text[80];
    wchar_t file[MAX_PATH],other[MAX_PATH];
    if(plain() && (!_wcsicmp(name,L"Main.c") || !_wcsicmp(name,L"Main.h") || !_wcsicmp(name,L"winservice.h"))) { note(L"The project already has a file with this name."); return 0; }
    if(!valid_extra(name)) { note(L"Use a name such as helper.c or helper.h."); return 0; }
    for(int i=0;i<extraCount;i++) if(!_wcsicmp(extras[i].name,name)) { open_extra(i); return 1; }
    if(extraCount>=255) { note(L"Too many source files."); return 0; }
    wcscpy(text,_wcsicmp(wcschr(name,'.'),L".h")?plain()?L"#include \"Main.h\"\r\n\r\n":L"#include \"ui.h\"\r\n\r\n":L"#pragma once\r\n");
    if(*path) {
        if(!extra_path(file,path,name)) { note(L"The project path is too long."); return 0; }
        for(int j=0;j<3*forms;j++) {
            file_for(other,path,j/3,j%3);
            if(!_wcsicmp(file,other)) { note(L"A form already uses this file name."); return 0; }
        }
        if(GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES && !(copy=read_text(file))) { note(L"The file is not UTF-8 text or is too large."); return 0; }
    }
    if(!copy) copy=_wcsdup(text);
    Extra *more=copy?realloc(extras,((size_t)extraCount+1)*sizeof *more):NULL;
    if(!more) { free(copy); note(L"Out of memory adding the file"); return 0; }
    extras=more;
    wcscpy(extras[extraCount].name,name); extras[extraCount].text=copy; extras[extraCount].open=1;
    extraCount++; extraRevision++; dirty=1; title(); open_extra(extraCount-1);
    return 1;
}
static void remove_extra(int i) {
    if(view==3) set_view(0);
    if(!flush_extra()) return;
    free(extras[i].text);
    memmove(extras+i,extras+i+1,(extraCount-i-1)*sizeof *extras);
    extraCount--; extraRevision++; extraActive=-1; set_source_text(2,L""); editorStale[2]=1;
    dirty=1; title(); note(L"Removed from the project. The file stays in its folder.");
}
/* Keep the eight most recent projects beside the other preferences. */
enum { RECENTS=8 };
static int recent_list(wchar_t list[RECENTS][MAX_PATH]) {
    wchar_t text[RECENTS*MAX_PATH+1]; DWORD size=sizeof text; int n=0; wchar_t *ctx;
    if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\VisualC",L"Recent",RRF_RT_REG_SZ,NULL,text,&size)!=ERROR_SUCCESS) return 0;
    for(wchar_t *p=wcstok_s(text,L"|",&ctx);p && n<RECENTS;p=wcstok_s(NULL,L"|",&ctx)) if(wcslen(p)<MAX_PATH) wcscpy(list[n++],p);
    return n;
}
static void recent_project(PCWSTR base) {
    static wchar_t list[RECENTS][MAX_PATH];
    wchar_t text[RECENTS*MAX_PATH+1],full[MAX_PATH];
    if(GetFullPathNameW(base,MAX_PATH,full,NULL)-1>=MAX_PATH-1) return;
    int n=recent_list(list),kept=1;
    wcscpy(text,full);
    for(int i=0;i<n && kept<RECENTS;i++) if(_wcsicmp(list[i],full)) { wcscat(text,L"|"); wcscat(text,list[i]); kept++; }
    RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\VisualC",L"Recent",REG_SZ,text,(DWORD)((wcslen(text)+1)*sizeof(wchar_t)));
}
/* Build and recovery folders carry the process that owns them. Another
   running VisualC keeps its own. A reused process number does not count. */
static int owner_alive(DWORD id) {
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,id);
    if(!process) return GetLastError()==ERROR_ACCESS_DENIED;
    wchar_t exe[MAX_PATH]; DWORD n=MAX_PATH,code=0;
    int alive=GetExitCodeProcess(process,&code) && code==STILL_ACTIVE &&
        (!QueryFullProcessImageNameW(process,0,exe,&n) || (wcsrchr(exe,L'\\') && !_wcsicmp(wcsrchr(exe,L'\\')+1,L"VisualC.exe")));
    CloseHandle(process); return alive;
}
static void remove_tree(PCWSTR dir) {
    wchar_t item[MAX_PATH]; WIN32_FIND_DATAW data;
    if(wcslen(dir)>MAX_PATH-4) return;
    swprintf_s(item,MAX_PATH,L"%s\\*",dir);
    HANDLE find=FindFirstFileW(item,&data);
    if(find!=INVALID_HANDLE_VALUE) {
        do {
            if(!wcscmp(data.cFileName,L".") || !wcscmp(data.cFileName,L"..") || wcslen(dir)+wcslen(data.cFileName)+2>MAX_PATH) continue;
            swprintf_s(item,MAX_PATH,L"%s\\%s",dir,data.cFileName);
            if(!(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW(item);
            else if(data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) RemoveDirectoryW(item);
            else remove_tree(item);
        } while(FindNextFileW(find,&data));
        FindClose(find);
    }
    RemoveDirectoryW(dir);
}
/* Accept only the exact generated pattern, prefix plus process number. */
static DWORD folder_owner(PCWSTR name,PCWSTR prefix) {
    size_t n=wcslen(prefix);
    if(wcsncmp(name,prefix,n) || !name[n] || wcslen(name+n)>10 || name[n+wcsspn(name+n,L"0123456789")]) return 0;
    return wcstoul(name+n,NULL,10);
}
static DWORD WINAPI sweep_builds(void *unused) {
    (void)unused;
    WIN32_FIND_DATAW data; wchar_t dir[80];
    SetThreadPriority(GetCurrentThread(),THREAD_MODE_BACKGROUND_BEGIN);
    HANDLE find=FindFirstFileW(L"build\\work*",&data);
    if(find==INVALID_HANDLE_VALUE) return 0;
    do {
        DWORD id=folder_owner(data.cFileName,L"work");
        if(!id || !(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || (data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) || owner_alive(id)) continue;
        swprintf_s(dir,80,L"build\\%s",data.cFileName); remove_tree(dir);
    } while(FindNextFileW(find,&data));
    FindClose(find); return 0;
}
/* Once a minute, unsaved work goes to build\recovery\<process>. The folder
   disappears on save, discard and normal exit. What remains at the next
   start comes from a crash or power loss. */
static wchar_t recoveryDir[64];
static void forget_recovery(void) {
    if(*recoveryDir) remove_tree(recoveryDir);
    *recoveryDir=0;
}
static int save_recovery(void) {
    wchar_t base[100],origin[100];
    if(hostFile>=0 || !dirty || drag || batch || !store_page()) return 0;
    swprintf_s(recoveryDir,64,L"build\\recovery\\%lu",GetCurrentProcessId());
    CreateDirectoryW(L"build\\recovery",NULL); CreateDirectoryW(recoveryDir,NULL);
    swprintf_s(base,100,L"%s\\Project.visualc",recoveryDir);
    swprintf_s(origin,100,L"%s\\origin.txt",recoveryDir);
    return write_project(base) && write_file(origin,path);
}
static int recover_from(PCWSTR dir) {
    static wchar_t origin[CAP]; wchar_t file[MAX_PATH];
    swprintf_s(file,MAX_PATH,L"%s\\origin.txt",dir);
    if(!read_file(file,origin) || wcslen(origin)>=MAX_PATH) return 0;
    swprintf_s(file,MAX_PATH,L"%s\\Project.visualc",dir);
    load_project(file);
    if(_wcsicmp(path,file)) return 0;
    /* Point back at the real project. Saving there stays the user's choice. */
    wcscpy(path,origin); remember_disk(*path?path:NULL);
    dirty=1; title(); return 1;
}
static void offer_recovery(void) {
    WIN32_FIND_DATAW data; wchar_t dir[80],file[120];
    HANDLE find=FindFirstFileW(L"build\\recovery\\*",&data);
    if(find==INVALID_HANDLE_VALUE) return;
    do {
        DWORD id=folder_owner(data.cFileName,L"");
        if(!id || !(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || owner_alive(id)) continue;
        swprintf_s(dir,80,L"build\\recovery\\%s",data.cFileName);
        swprintf_s(file,120,L"%s\\origin.txt",dir);
        if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) { remove_tree(dir); continue; }
        static wchar_t origin[CAP]; wchar_t text[MAX_PATH+160];
        if(!read_file(file,origin) || wcslen(origin)>=MAX_PATH) continue;
        swprintf_s(text,_countof(text),L"VisualC closed before %s was saved. Recover the unsaved changes? No deletes them.",
            *origin?(wcsrchr(origin,L'\\')?wcsrchr(origin,L'\\')+1:origin):L"your new project");
        int answer=vc_message(frame,text,L"Recover project",MB_YESNOCANCEL);
        if(answer==IDNO) { remove_tree(dir); continue; }
        if(answer==IDYES) {
            /* Keep the recovered copy until the new window has its own. */
            if(recover_from(dir) && save_recovery()) { remove_tree(dir); note(L"Recovered unsaved changes. Save the project to keep them."); }
            else note(L"Could not recover the project. Its files remain in build\\recovery.");
        }
        break;
    } while(FindNextFileW(find,&data));
    FindClose(find);
}
