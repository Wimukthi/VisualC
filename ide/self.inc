/* The IDE is an ordinary collection of source files. Keep only the selected
   file in the editor. Save via a sibling temp file and guard external edits. */
static const wchar_t *baseFiles[]={
 L"ide\\Main.form",L"ide\\Main.c",L"ide\\state.h",
 L"ide\\extensions.h",L"ide\\custom.inc",L"ide\\generate.c",L"ide\\command_ids.h",
 L"ide\\commands.def",L"ide\\roles.def",
 L"ide\\self.inc",L"ide\\project.inc",L"ide\\newproject.inc",L"ide\\projectfile.inc",L"ide\\pages.inc",L"ide\\safety.inc",L"ide\\checked.inc",L"ide\\lessons.inc",L"ide\\menus.inc",L"ide\\safety.def",L"native\\safety.h",L"ide\\preview.inc",L"ide\\files.inc",L"ide\\dialogs.inc",
 L"ide\\workspace.inc",L"ide\\shell.inc",L"ide\\trace.inc",L"ide\\layout.inc",L"ide\\bars.inc",L"ide\\areas.inc",L"ide\\start.inc",L"ide\\dock.inc",L"ide\\sheet.inc",L"ide\\dress.inc",L"ide\\tips.inc",L"ide\\preferences.inc",L"ide\\options.inc",L"ide\\options.def",L"ide\\schemes.def",L"ide\\browser.inc",L"ide\\match.inc",L"ide\\search.inc",L"ide\\problems.inc",L"ide\\errors.def",L"ide\\navigate.inc",L"ide\\canvas.inc",
 L"ide\\paint.inc",L"ide\\icons.inc",L"ide\\settings.inc",L"ide\\editor.inc",
 L"ide\\text.inc",L"ide\\pictures.inc",L"ide\\code.inc",L"ide\\find.inc",L"ide\\semantic.inc",L"ide\\debug.inc",
 L"ide\\update.inc",L"ide\\signature.inc",L"ide\\update_key.h",L"ide\\test.inc",L"ide\\visual_test.inc",L"ide\\project_test.inc",L"ide\\feature_test.inc",L"ide\\kind_test.inc",L"ide\\widget_test.inc",L"ide\\safety_test.inc",L"ide\\checked_test.inc",L"ide\\lesson_test.inc",L"ide\\menu_test.inc",L"ide\\workspace_test.inc",L"ide\\code_test.inc",L"ide\\property_test.inc",L"runtime.c",L"controls.inc",L"vc.c",L"vc.h",
 L"theme.inc",L"box.inc",L"headless.c",L"winservice.c",L"winservice.h",L"properties.def",L"functions.def",L"installed.inc",L"build.c",L"build.h",L"bootstrap.c",L"binding.c",
 L"activex.c",L"widgets.c",L"smooth.inc",L"draw.inc",L"widgets.h",L"native\\service.c",L"native\\service.h",L"native\\clang.def",
 L"native\\sqlite.def",L"native\\sqlite.h",L"version.h",L"assets\\VisualC.rc",
 L"assets\\manifest.rc",L"visualc.manifest",L"compiler.cmd",L"compile.cmd",
 L"toolchain.cmd",L"bootstrap.cmd",L"check.cmd"
};
enum { BASE_FILES=_countof(baseFiles), CREATE_BASE=INT_MAX-NEWCOMMAND };
static PCWSTR *host_files;
static int hostCount,designEnd,formsEnd;
#define HOST_COUNT hostCount

/* The currently running shell uses the immutable generated tables. This
   small, separate source catalog includes changes before the next build. */
typedef struct {
    int slot,kind;
    wchar_t file[96],handler[96],title[64],key[64];
    struct CommandInfo info;
} DesignEntry;
static DesignEntry *additions;
/* Assemble the replacement in isolation. A failed scan leaves every
   pointer in the active catalog valid. Preserve selections by filename,
   since adding a sparse design may shift the dense runtime indexes. */
static int source_catalog(void) {
    Inventory inventory={0};
    if(!ext_scan(&inventory)) {
        note(L"Conflicting or unreadable form metadata."); return 0;
    }
    DesignEntry *next=calloc(inventory.count,sizeof *next);
    PCWSTR *paths=calloc(BASE_FILES+2u*inventory.count,sizeof *paths);
    if(!next || !paths) {
        free(next); free(paths); free(inventory.items); return 0;
    }
    memcpy(paths,baseFiles,sizeof baseFiles);
    int count=BASE_FILES;
    for(int i=0;i<inventory.count;i++) {
        ExtFile *e=inventory.items+i;
        if(!strcmp(e->stem,"Main")) continue;
        DesignEntry *item=next+count-BASE_FILES;
        item->slot=e->slot; item->kind=e->kind;
        swprintf_s(item->file,96,L"ide\\%hs.form",e->stem);
        swprintf_s(item->key,64,L"%hs",e->key);
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,e->title,-1,item->title,64))
            wcscpy(item->title,item->key);
        item->info=(struct CommandInfo){item->key,{EXT_BASE+i,item->title,L""},item->key};
        paths[count++]=item->file;
    }
    formsEnd=count; designEnd=BASE_FILES+inventory.numbered;
    free(inventory.items);
    for(int i=0;i<designEnd-BASE_FILES;i++) {
        DesignEntry *e=next+i;
        if(e->kind!=EXT_COMMAND) continue;
        swprintf_s(e->handler,96,L"ide\\Custom%02dCommand.inc",e->slot);
        if(GetFileAttributesW(e->handler)!=INVALID_FILE_ATTRIBUTES) paths[count++]=e->handler;
    }
    int selected=hostFile>=BASE_FILES?-1:hostFile,design=0;
    for(int i=BASE_FILES;i<count;i++) {
        if(hostFile>=BASE_FILES && !wcscmp(paths[i],host_files[hostFile])) selected=i;
        if(lastDesign>=BASE_FILES && !wcscmp(paths[i],host_files[lastDesign])) design=i;
    }
    free(host_files); free(additions);
    host_files=paths; additions=next; hostCount=count;
    hostFile=selected<count?selected:-1; lastDesign=design;
    return 1;
}
static int surface_kind(void) {
    if(hostFile==0) return EXT_ROOT;
    return hostFile>=BASE_FILES && hostFile<formsEnd?additions[hostFile-BASE_FILES].kind:0;
}
static int design_kind(void) {
    return hostFile>=BASE_FILES && hostFile<designEnd?additions[hostFile-BASE_FILES].kind:0;
}
static PCWSTR host_caption(int i) {
    return i>=BASE_FILES && i<designEnd?additions[i-BASE_FILES].title:host_files[i];
}
/* Route File > Open through the same project as the Explorer. Treating
   a shell surface as a standalone app would look for unrelated C siblings. */
static int host_document(PCWSTR absolute) {
    if(!hostCount && !source_catalog()) return -1;
    wchar_t full[MAX_PATH];
    for(int i=0;i<HOST_COUNT;i++) {
        DWORD n=GetFullPathNameW(host_files[i],MAX_PATH,full,NULL);
        if(n && n<MAX_PATH && !_wcsicmp(full,absolute)) return i;
    }
    return -1;
}
/* Main.c and state.h retain their original tab numbers. All other
   designer documents are addressed by filename, independent of ordering. */
static int host_visual(int file) {
    return file>=0 && wcsstr(host_files[file],L".form")!=NULL;
}
static int command_surface(void) {
    int kind=surface_kind();
    return kind==EXT_COMMAND || kind==EXT_BAR || kind==EXT_MENU || kind==EXT_CONTEXT;
}
static const struct CommandInfo *command_info(PCWSTR key) {
    if(!wcsncmp(key,L"custom",6)) for(int i=0;i<designEnd-BASE_FILES;i++) {
        DesignEntry *e=additions+i;
        if(e->kind!=EXT_MENU && !wcscmp(key,e->key)) return &e->info;
    }
    for(size_t i=0;i<_countof(catalog);i++) if(!wcscmp(catalog[i].key,key)) return catalog+i;
    return NULL;
}
/* Validate the same roles as the compiler before replacing the good file.
   Control names are the link to dialog IDs, independent of z-order. */
#define ROLE(form,kind,name,id) {L"ide\\" VC_WIDEN(#form) L".form",VC_WIDEN(#kind),VC_WIDEN(#name)},
static const struct HostRole { PCWSTR file,kind,name; } hostRoles[]={
#include "roles.def"
};
#undef ROLE
static int renderer_slot(const Widget *a) {
    if(hostFile<0 || design_kind()) return 0;
    for(size_t i=0;i<_countof(hostRoles);i++)
        if(!wcscmp(a->name,hostRoles[i].name) && !wcscmp(hostRoles[i].file,host_files[hostFile])) return 1;
    return 0;
}
static int binds_action(const Widget *a) {
    if(!a || hostFile<0) return 0;
    int k=type_of(a->kind);
    if(command_surface()) return !k;
    return surface_kind() && !renderer_slot(a) && (!k || k==3 || k==4);
}
static int check_surface(const Design *d) {
    int required=0;
    for(size_t i=0;i<_countof(hostRoles);i++) {
        const struct HostRole *r=hostRoles+i;
        if(wcscmp(r->file,host_files[hostFile])) continue;
        required++;
        int j=0;
        for(;j<d->count;j++) {
            const Widget *a=d->controls+j;
            if(!wcscmp(r->kind,a->kind) && !wcscmp(r->name,a->name)) break;
        }
        if(j==d->count) {
            wchar_t error[160];
            swprintf_s(error,160,L"Restore the required %s named %s before saving.",r->kind,r->name);
            note(error); return 0;
        }
    }
    if(surface_kind()!=EXT_HEADINGS) {
        for(int j=0;j<d->count;j++) {
            const Widget *a=d->controls+j;
            int k=type_of(a->kind);
            if(!command_surface()) {
                if(renderer_slot(a)) continue;
                if(k>(surface_kind()==EXT_DIALOG?8:7)) { note(L"Unsupported dock window control."); return 0; }
                if(!binds_action(a) || ((k || surface_kind()==EXT_DIALOG) && !*a->binding)) continue;
            } else if(k==1) continue;
            const struct CommandInfo *info=command_info(a->binding);
            if(design_kind()==EXT_COMMAND && info && info->action.id>=EXT_BASE) {
                for(int i=0;i<designEnd-BASE_FILES;i++) if(info==&additions[i].info && additions[i].kind==EXT_COMMAND) {
                    note(L"Command sequences cannot call other sequences."); return 0;
                }
            }
            if(!binds_action(a) || !info) {
                note(L"Select a command for each Button. Labels are separators."); return 0;
            }
        }
    } else if(required!=d->count) {
        note(L"Use New menu to create an additional heading."); return 0;
    }
    return 1;
}
/* F7 returns to the most recent design, even after jumping into C. */
static int hostTop;
static FILETIME hostStamp;
static wchar_t hostDir[80];
static char hostTarget[48];
static int hostLaunch;
static int valid_host_form(const Design *d) {
    int code=0,status=0;
    for(int i=0;i<d->count;i++) {
        const Widget *a=d->controls+i;
        if(!wcscmp(a->name,L"source") && !wcscmp(a->kind,L"Edit")) code++;
        if(!wcscmp(a->name,L"status") && !wcscmp(a->kind,L"Label")) status++;
    }
    return code==1 && status==1;
}
/* Check the timestamp recorded when the file was opened. A rebuilt child
   can be editing the same tree as its parent, so blindly overwriting here
   would discard another window’s work. Stage writes beside the destination. */
static int host_save(void) {
    if(!dirty) return 1;
    if(job) { note(L"Wait for the self-build to finish before saving"); return 0; }
    WIN32_FILE_ATTRIBUTE_DATA data;
    if(!GetFileAttributesExW(path,GetFileExInfoStandard,&data) ||
       CompareFileTime(&hostStamp,&data.ftLastWriteTime)!=0) {
        note(L"Source changed on disk. Copy your edits and reopen the file."); return 0;
    }
    if(host_visual(hostFile) && !check_surface(&doc)) return 0;
    capture_source();
    PCWSTR contents=host_visual(hostFile)?serialize_page(&doc):source[0];
    wchar_t tmp[MAX_PATH+32]; swprintf_s(tmp,_countof(tmp),L"%s.%lu.tmp",path,GetCurrentProcessId());
    if(!write_file(tmp,contents) || !MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        note(L"Could not save IDE source"); return 0;
    }
    if(GetFileAttributesExW(path,GetFileExInfoStandard,&data)) hostStamp=data.ftLastWriteTime;
    if(design_kind()) wcscpy(additions[hostFile-BASE_FILES].title,doc.title);
    dirty=0; title(); note(L"VisualC source saved"); return 1;
}
static void host_load(int file) {
    wchar_t *text=NULL;
    static Design shell;
    wchar_t absolute[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA data;
    if(GetFullPathNameW(host_files[file],MAX_PATH,absolute,NULL)>=MAX_PATH ||
       !GetFileAttributesExW(absolute,GetFileExInfoStandard,&data) || (!host_visual(file) && !(text=read_text(absolute)))) {
        note(L"Missing or oversized IDE source file"); return;
    }
    /* Form text can exceed the C editor buffer. Retain only the title here. */
    if(host_visual(file)) {
        wchar_t *layout=read_layout(absolute);
        if(!parse(layout,&shell)) { note(L"Could not parse the designer file"); return; }
        move_design(&doc,&shell);
    }
    clear_breakpoints(); clear_stack(undo,&nu); clear_stack(redo,&nr);
    if(hostFile<0) {
        for(int i=0;i<forms;i++) free_page(pages+i);
        lastDesign=0;
    }
    if(host_visual(file)) lastDesign=file;
    hostStamp=data.ftLastWriteTime; hostFile=file; closed=0;
    if(hostFile<hostTop || hostFile>=hostTop+3) hostTop=max(0,hostFile-2);
    hidden[PROJECT]=0;
    wcscpy(path,absolute); active=0; forms=first=1; dirty=0; tool=-1; view=0;
    settings=(Settings){0,1,L"VisualC",0,0,0,0,1};
    set_source_text(0,text?text:doc.title); free(text); set_source_text(1,L""); reset_editors();
    release_extras(extras,extraCount); extras=NULL; extraCount=0; extraActive=-1; set_source_text(2,L"");
    remember_disk(NULL); forget_recovery();
    reference_reset(); sync_props(); set_view(!host_visual(file)); title();
    note(L"VisualC source    •    Ctrl+S save    •    F5 build and launch a new IDE    •    Ctrl+PgDn next file");
}
static void host_open(int file) {
    if(!hostCount && !source_catalog()) return;
    if(file>=0 && file<HOST_COUNT && file!=hostFile && can_close(app)) host_load(file);
}
/* The name of a shell region identifies its child surface. Only use names
   already registered in the project, never a path supplied via a caption. */
static int host_drill(void) {
    if(!current() || hostFile<0 || view) return 0;
    PCWSTR name=current()->name;
    wchar_t target[100];
    if(!hostFile) {
        PCWSTR childName=!wcscmp(name,L"chrome")?L"MenuBar":
            !wcscmp(name,L"toolbox")?L"Toolbox":!wcscmp(name,L"explorer")?L"Explorer":
            !wcscmp(name,L"inspector")?L"Properties":!wcscmp(name,L"layout")?L"FormLayout":
            !wcscmp(name,L"source")?L"Editor":NULL;
        if(!childName) return 0;
        swprintf_s(target,100,L"ide\\%s.form",childName);
    } else if(wcsstr(host_files[hostFile],L"MenuBar.form")) {
        swprintf_s(target,100,L"ide\\%sMenu.form",name);
    } else return 0;
    for(int i=0;i<HOST_COUNT;i++) if(!_wcsicmp(target,host_files[i])) {
        host_open(i); return 1;
    }
    return 0;
}
void open_self(void) {
    if(!can_close(app) || !source_catalog()) return;
    host_load(1);
}

/* A new surface is a single normal form. CREATE_NEW prevents a second
   running IDE from overwriting this one. No generated C enters the tree. */
static int create_surface(int kind) {
    if(kind<EXT_PANE || kind>EXT_COMMAND || !can_close(app) || !source_catalog()) return 0;
    int slot=0,index=0;
    for(;;slot++) {
        if(index<designEnd-BASE_FILES && additions[index].slot==slot) { index++; continue; }
        /* Do not accidentally attach an orphaned handler to a new design. */
        wchar_t code[64]; swprintf_s(code,64,L"ide\\Custom%02dCommand.inc",slot);
        if(GetFileAttributesW(code)==INVALID_FILE_ATTRIBUTES) break;
    }
    ExtFile e={0}; ext_name(&e,slot,kind);
    wchar_t file[64]; swprintf_s(file,64,L"ide\\%hs.form",e.stem);
    const char *templates[]={"",
        "Dock window %d|1 248 280 0 0 1 1\nLabel heading 12 12 224 26 x - Quick actions\nButton output 12 48 224 32 x:output - Toggle output\n",
        "Menu %d|1 340 240 0 0 1 1\nButton output 8 8 324 29 x:output - Toggle output\n",
        "Toolbar %d|1 680 104 0 0 1 1\nButton output 8 12 112 30 -:output - Output\n",
        "Command %d|1 340 240 0 0 1 1\nButton step1 8 8 324 30 x:output - Toggle output\nLabel result 8 48 324 26 x - Command finished\n"};
    char text[512]; int n=sprintf(text,templates[kind],slot+1);
    HANDLE f=CreateFileW(file,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE) { note(L"Could not create a new design file."); return 0; }
    DWORD written=0;
    BOOL ok=WriteFile(f,text,(DWORD)n,&written,NULL);
    CloseHandle(f);
    if(!ok || written!=(DWORD)n) { DeleteFileW(file); note(L"Could not write design."); return 0; }
    if(!source_catalog()) return 0;
    for(int i=BASE_FILES;i<hostCount;i++) if(!wcscmp(file,host_files[i])) {
        host_load(i);
        if(hostFile!=i) return 0;
        toggle_panel(PROPERTIES,1);
        SetFocus(prop[1]); SendMessageW(prop[1],EM_SETSEL,0,-1);
        note(L"Name your design in Title. Enter accepts. Select a button to choose an action.");
        return 1;
    }
    return 0;
}
/* Code is opt-in. A purely visual command needs no sidecar at all.
   Reopening an existing handler always preserves the user's implementation. */
static void edit_handler(void) {
    if(design_kind()!=EXT_COMMAND || !can_close(app)) return;
    DesignEntry *e=additions+hostFile-BASE_FILES;
    wchar_t file[64]; wcscpy(file,e->handler);
    HANDLE h=CreateFileW(file,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h!=INVALID_HANDLE_VALUE) {
        char stub[384];
        int n=sprintf(stub,"/* Called after the visual steps. Use command(OUTPUT) to toggle the log. */\r\n"
            "static void custom%02d_click(void) {\r\n    /* Your C code here */\r\n}\r\n",e->slot);
        DWORD bytes=0;
        BOOL ok=WriteFile(h,stub,(DWORD)n,&bytes,NULL);
        CloseHandle(h);
        if(!ok || bytes!=(DWORD)n) { DeleteFileW(file); note(L"Could not write the handler."); return; }
    } else if(GetLastError()!=ERROR_FILE_EXISTS) { note(L"Could not create the command handler."); return; }
    if(!source_catalog()) return;
    for(int i=designEnd;i<hostCount;i++) if(!_wcsicmp(host_files[i],file)) {
        host_load(i);
        if(hostFile==i) {
            static const wchar_t slot[]=L"/* Your C code here */"; PCWSTR at=wcsstr(codeText,slot); int from=at?(int)(at-codeText):0;
            if(at) SendMessageW(app->source,EM_SETSEL,(WPARAM)from,from+(LPARAM)_countof(slot)-1);
        }
        return;
    }
}
/* Keep the running executable intact. Every parent process owns a separate
   build directory, allowing the resulting child to repeat the same cycle. */
static void host_build(int launch) {
    if(job || debugging() || (child && WaitForSingleObject(child,0)==WAIT_TIMEOUT)) {
        note(L"Close the previous child window before rebuilding"); return;
    }
    if(!host_save()) return;
    if(child) { CloseHandle(child); child=NULL; }
    hostLaunch=launch;
    sprintf(hostTarget,"host%lu",GetCurrentProcessId());
    swprintf_s(hostDir,80,L"build\\%hs",hostTarget);
    start_build(3);
}
static void host_finished(DWORD result) {
    static wchar_t log[CAP];
    wchar_t logpath[128]; swprintf_s(logpath,128,L"%s\\build.log",hostDir);
    showlog=1; arrange();
    if(!read_file(logpath,log) || !*log) wcscpy(log,result?L"Self-build failed. Check the source and compiler.":L"Self-build succeeded.");
    SetWindowTextW(output,log);
    if(result) { note(L"VisualC build failed. See Output."); return; }
    wchar_t exe[160]; swprintf_s(exe,160,L"%s\\VisualC.exe",hostDir);
    if(!hostLaunch) { note(exe); return; }
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    wchar_t args[200]; swprintf_s(args,200,L"\"%s\" --self",exe);
    if(!CreateProcessW(exe,args,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)) { note(L"Could not launch the rebuilt IDE"); return; }
    CloseHandle(pi.hThread); child=pi.hProcess; SetTimer(frame,43,300,NULL);
    note(L"Rebuilt VisualC launched    •    Close the child before running again");
}
