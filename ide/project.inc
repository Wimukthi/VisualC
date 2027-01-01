/* Each project owns three UTF-8 sibling files. Compilation uses a snapshot. */
static const wchar_t *ext[]={L".form",L".c",L".state.h"};
static void sibling(wchar_t *s,PCWSTR base,int i) {
    wcscpy(s,base); wcscpy(wcsrchr(s,L'.'),ext[i]);
}
static int write_file(PCWSTR dest,PCWSTR text) {
    if(!text) return 0;
    int len=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,-1,NULL,0,NULL,NULL);
    char *b=malloc(len);
    if (!len || !b) { free(b); return 0; }
    WideCharToMultiByte(CP_UTF8,0,text,-1,b,len,NULL,NULL);
    FILE *f=_wfopen(dest,L"wb");
    int ok=f && fwrite(b,1,len-1,f)==(size_t)(len-1);
    if (f && fclose(f)) ok=0;
    free(b); return ok;
}
/* Disk files are UTF-8. Normalize LF to CRLF once at the boundary and
   reject malformed or oversized input before it reaches the editor. */
static int read_file(PCWSTR name,wchar_t *dst) {
    FILE *f=_wfopen(name,L"rb");
    if (!f) return 0;
    static char buf[CAP*4];
    size_t size=fread(buf,1,sizeof buf,f);
    int ok=!ferror(f) && size<sizeof buf;
    fclose(f);
    if (!ok) return 0;
    buf[size]=0;
    static wchar_t temp[CAP];
    if (!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,buf,-1,temp,CAP)) return 0;
    int j=0;
    for (int i=temp[0]==0xfeff;temp[i];i++) {
        if (j>CAP-3) return 0;
        if (temp[i]=='\n' && (!i || temp[i-1]!='\r')) dst[j++]='\r';
        dst[j++]=temp[i];
    }
    dst[j]=0; return 1;
}
/* Designs may be much larger than the RichEdit text buffer. The UI
   thread reuses one UTF-16 scratch area for the next parse or save. */
static wchar_t *layoutText;
static size_t layoutCapacity;
static int layout_space(size_t n) {
    if(n<=layoutCapacity) return 1;
    if(n>SIZE_MAX/sizeof(wchar_t)) return 0;
    wchar_t *p=realloc(layoutText,n*sizeof *p);
    if(!p) return 0;
    layoutText=p; layoutCapacity=n; return 1;
}
static wchar_t *read_layout(PCWSTR pathName) {
    FILE *f=_wfopen(pathName,L"rb");
    if(!f) return NULL;
    __int64 size=_filelengthi64(_fileno(f));
    char *bytes=size>0 && size<INT_MAX?malloc((size_t)size):NULL;
    int ok=bytes && fread(bytes,1,(size_t)size,f)==(size_t)size && !ferror(f);
    fclose(f);
    int n=ok && layout_space((size_t)size+1)?
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)size,layoutText,(int)size):0;
    free(bytes);
    if(!n) return NULL;
    layoutText[n]=0;
    if(wcslen(layoutText)!=(size_t)n) return NULL;
    return layoutText+(*layoutText==0xfeff);
}
static void free_page(Document *p) {
    free(p->layout.controls);
    free(p->code[0]); free(p->code[1]);
    *p=(Document){0};
}
static int page_code(Document *p,PCWSTR body,PCWSTR state) {
    wchar_t *a=_wcsdup(body),*b=_wcsdup(state);
    if(!a || !b) { free(a); free(b); return 0; }
    free(p->code[0]); free(p->code[1]);
    p->code[0]=a; p->code[1]=b;
    return 1;
}
static void release_pages(Document *list,int count) {
    if(list) for(int i=0;i<count;i++) free_page(list+i);
    free(list);
}
/* Only the active page has live UI state. Flush it before switching
   forms, saving the project or preparing input for a background build. */
static int store_page(void) {
    capture_source();
    if(!copy_design(&pages[active].layout,&doc)) { note(L"Cannot snapshot this form."); return 0; }
    if(page_code(pages+active,source[0],source[1])) return 1;
    note(L"Not enough memory to save source.");
    return 0;
}
static void load_page(int n,int tab) {
    if(!copy_design(&doc,&pages[n].layout)) { note(L"Out of memory loading form."); return; }
    clear_stack(undo,&nu); clear_stack(redo,&nr);
    active=n; view=0; tool=-1; outlineStart=0;
    wcscpy(source[0],pages[n].code[0]); wcscpy(source[1],pages[n].code[1]);
    switch_view(tab); title(); sync_props(); redraw();
}
static void goto_page(int n,int tab) {
    if (n<0 || n>=forms) return;
    if (n==active) { switch_view(tab); return; }
    if(store_page()) load_page(n,tab);
}
static void add_form(void) {
    if(forms>=INT_MAX/3) return; /* Three files per form. */
    if(!store_page()) return;
    Document *grown=realloc(pages,(forms+1)*sizeof *pages);
    if (!grown) { note(L"Not enough memory for another form"); return; }
    pages=grown;
    Document *p=&pages[forms];
    *p=(Document){0};
    p->layout=(Design){.width=440,.height=300,.sel=-1,.startX=50,.startY=50};
    swprintf_s(p->layout.title,64,L"Form%d",forms+1);
    if(!page_code(p,L"#include \"Main.ui.h\"\r\n",L"typedef struct { unsigned count; } MainState;\r\n")) { note(L"Cannot allocate form source."); return; }
    forms++; dirty=1; load_page(forms-1,0);
    note(L"Use ui_show(form number) in a handler to open this form.");
}
static void file_for(wchar_t *dest,PCWSTR base,int n,int i) {
    if (!n) { sibling(dest,base,i); return; }
    wcscpy(dest,base);
    swprintf_s(wcsrchr(dest,L'.'),MAX_PATH-(wcsrchr(dest,L'.')-dest),L".Form%d%s",n+1,ext[i]);
}

static Settings settings={0,1,L"Application",0,0,0,1},buildSettings;
static int valid_export(PCWSTR name) {
    if (!*name || name[wcsspn(name,L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")]) return 0;
    if (!_wcsicmp(name,L"con") || !_wcsicmp(name,L"prn") || !_wcsicmp(name,L"aux") || !_wcsicmp(name,L"nul")) return 0;
    return !(wcslen(name)==4 && (!_wcsnicmp(name,L"com",3) || !_wcsnicmp(name,L"lpt",3)) && iswdigit(name[3]));
}
/* Header fields after the rectangle store project options. Control rows
   have eight tokens followed by free text, which may itself contain pipes.
   The returned buffer is shared and must be consumed before the next call. */
static wchar_t *serialize_page(const Design *page) {
    /* Reserve the actual string lengths plus numeric fields and separators. */
    size_t needed=512;
    for(int j=0;j<page->count;j++) {
        const Widget *a=page->controls+j;
        needed+=64+wcslen(a->name)+wcslen(a->kind)+wcslen(a->anchor)+wcslen(a->binding)+wcslen(a->event)+wcslen(a->text);
    }
    if(!layout_space(needed)) return NULL;
    wchar_t *out=layoutText;
    size_t n=swprintf_s(out,needed,L"%s|1 %d %d %d %d %d %d %d %d %s %d %d %d %d %d %d%s\r\n",page->title,page->width,page->height,page->startX,page->startY,forms,first,settings.optimize,settings.strict,settings.name,settings.theme,settings.warn,settings.symbols,settings.major,settings.minor,settings.patch,page->descriptor);
    for (int j=0;j<page->count;j++) {
        const Widget *a=&page->controls[j];
        n+=swprintf_s(out+n,needed-n,L"%s %s %d %d %d %d %s%s%s %s %s\r\n",
            a->kind,a->name,a->x,a->y,a->w,a->h,a->anchor,*a->binding?L":":L"",a->binding,a->event,a->text);
    }
    return out;
}
static int compare_names(const void *a,const void *b) {
    return wcscmp(*(PCWSTR const *)a,*(PCWSTR const *)b);
}
/* Tokenization modifies buf. Parse into a scratch Design so a bad row
   cannot replace a good document halfway through loading. The same parser
   handles application forms and the IDE’s own visual surfaces. */
static int parse(wchar_t *buf,Design *d) {
    if(!buf) return 0;
    Widget *items=d->controls;
    *d=(Design){.sel=-1,.controls=items,.capacity=d->capacity};
    wchar_t *ctx,*row=wcstok_s(buf,L"\r\n",&ctx);
    if (!row || swscanf(row,L"%63[^|]|1 %d %d %d %d",d->title,&d->width,&d->height,&d->startX,&d->startY)<3 || d->startX<0 || d->startX>100 || d->startY<0 || d->startY>100 ||
        wcspbrk(d->title,L"\"\\") || d->width<120 || d->height<100 || d->width>2400 || d->height>1600) return 0;
    wchar_t *meta=wcsstr(wcschr(row,L'|'),L" @");
    if(meta) {
        if(wcslen(meta)>=_countof(d->descriptor)) return 0;
        wcscpy(d->descriptor,meta);
    }
    while ((row=wcstok_s(NULL,L"\r\n",&ctx))) {
        if(!reserve_controls(d,(size_t)d->count+1)) return 0;
        Widget *a=&d->controls[d->count++];
        *a=(Widget){0};
        int n=0;
        wchar_t flags[124];
        if (swscanf(row,L"%15ls %63ls %d %d %d %d %123ls %63ls%n",a->kind,a->name,&a->x,&a->y,&a->w,&a->h,flags,a->event,&n)!=8) return 0;
        wchar_t *binding=wcschr(flags,L':');
        if (binding) {
            *binding++=0;
            if (wcslen(binding)>=112 || binding[wcsspn(binding,L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")]) return 0;
            wcscpy(a->binding,binding);
        }
        if (wcslen(flags)>=8) return 0;
        wcscpy(a->anchor,flags);
        if (
            type_of(a->kind)<0 || !valid_id(a->name) || (wcscmp(a->event,L"-") && !valid_id(a->event)) ||
            a->x<0 || a->y<0 || a->w<1 || a->h<1 || a->w>d->width || a->h>d->height ||
            a->x>d->width-a->w || a->y>d->height-a->h || wcslen(row+n)>220 ||
            a->anchor[wcsspn(a->anchor,L"xyb-")]) return 0;
        if (row[n]==' ') n++;
        if (wcslen(row+n)>=220) return 0;
        wcscpy(a->text,row+n);
    }
    /* Compare sorted references so validation preserves designer z-order. */
    if(d->count>1) {
        PCWSTR *names=malloc((size_t)d->count*sizeof *names);
        if(!names) return 0;
        for(int i=0;i<d->count;i++) names[i]=d->controls[i].name;
        qsort(names,d->count,sizeof *names,compare_names);
        for(int i=1;i<d->count;i++) if(!wcscmp(names[i-1],names[i])) { free(names); return 0; }
        free(names);
    }
    return 1;
}
static int host_document(PCWSTR absolute);
static void host_load(int file);
static int save_project(int saveas) {
    if(hostFile>=0) return host_save();
    if(!store_page()) return 0;
    wchar_t base[MAX_PATH]={0},dest[MAX_PATH],tmp[MAX_PATH];
    if (!saveas) wcscpy(base,path);
    if (!*base) {
        OPENFILENAMEW of={sizeof of};
        of.hwndOwner=frame; of.lpstrFilter=L"VisualC form\0*.form\0"; of.lpstrFile=base;
        of.nMaxFile=MAX_PATH-36; of.lpstrDefExt=L"form"; of.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
        if (!GetSaveFileNameW(&of)) return 0;
        if (!wcsrchr(base,L'.') || _wcsicmp(wcsrchr(base,L'.'),L".form")) { note(L"Use a .form extension"); return 0; }
        if(host_document(base)>=0) {
            note(L"Choose a project name outside the IDE source files."); return 0;
        }
        for (int j=0;j<3*forms;j++) {
            file_for(dest,base,j/3,j%3);
            if (GetFileAttributesW(dest)!=INVALID_FILE_ATTRIBUTES && _wcsicmp(base,path)) {
                if (vc_message(frame,L"Replace the existing form, C and state files for this project?",L"VisualC",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return 0;
                break;
            }
        }
    }
    for (int j=0;j<3*forms;j++) {
        file_for(dest,base,j/3,j%3);
        swprintf_s(tmp,MAX_PATH,L"%s.tmp%u",dest,GetCurrentProcessId());
        if (!write_file(tmp,j%3?pages[j/3].code[j%3-1]:serialize_page(&pages[j/3].layout))) goto fail;
    }
    for (int j=0;j<3*forms;j++) {
        file_for(dest,base,j/3,j%3); swprintf_s(tmp,MAX_PATH,L"%s.tmp%u",dest,GetCurrentProcessId());
        if (!MoveFileExW(tmp,dest,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) goto fail;
    }
    wcscpy(path,base); dirty=0; title(); note(L"Saved layout, C source and state header"); return 1;
fail:
    vc_message(frame,L"Could not save all files. Check permissions and available disk space.",L"VisualC",MB_ICONERROR);
    return 0;
}
void save_click(Main *m) { (void)m; save_project(0); }
int can_close(Main *m) {
    (void)m;
    if (debugging()) { note(L"Stop debugging first"); return 0; }
    if (job) { note(L"Wait for the current build to finish"); return 0; }
    if (!dirty) return 1;
    int a=vc_message(frame,L"Save changes to this project?",L"VisualC",MB_YESNOCANCEL);
    return a==IDNO || (a==IDYES && save_project(0));
}
static void reset_view(void) {
    clear_breakpoints();
    clear_stack(undo,&nu); clear_stack(redo,&nr);
    dirty=view=showlog=0; tool=-1; zoom=100;
    title(); sync_props(); switch_view(0);
}
void new_click(Main *m) {
    if (!can_close(m)) return;
    Document *one=calloc(1,sizeof *pages);
    if (!one) return;
    reference_reset();
    hostFile=-1; release_pages(pages,forms); pages=one;
    active=0; forms=first=1; settings=(Settings){0,1,L"Application",0,0,0,1};
    free(doc.controls);
    doc=(Design){.width=480,.height=320,.sel=-1,.title=L"Main"};
    *path=0;
    wcscpy(source[0],L"#include \"Main.ui.h\"\r\n");
    wcscpy(source[1],L"typedef struct {\r\n    unsigned count;\r\n} MainState;\r\n");
    reset_view();
}
static void load_project(PCWSTR base);
void open_click(Main *m) {
    if (!can_close(m)) return;
    wchar_t base[MAX_PATH]={0};
    OPENFILENAMEW of={sizeof of};
    of.hwndOwner=frame; of.lpstrFilter=L"VisualC form\0*.form\0"; of.lpstrFile=base;
    of.nMaxFile=MAX_PATH-36; of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&of)) return;
    int surface=host_document(base);
    if(surface>=0) { host_load(surface); return; }
    load_project(base);
}
static void load_project(PCWSTR base) {
    wchar_t file[MAX_PATH];
    wchar_t *buf=read_layout(base);
    int count=1,start=1;
    if (!buf) { note(L"Cannot read project"); return; }
    wchar_t *tail=wcschr(buf,L'|');
    Settings incomingSettings={0,1,L"Application",0,0,0,1};
    if (tail) swscanf(tail,L"|1 %*d %*d %*d %*d %d %d %d %d %48ls %d %d %d %d %d %d",&count,&start,
        &incomingSettings.optimize,&incomingSettings.strict,incomingSettings.name,
        &incomingSettings.theme,&incomingSettings.warn,&incomingSettings.symbols,&incomingSettings.major,&incomingSettings.minor,&incomingSettings.patch);
    if ((unsigned)incomingSettings.theme>2 || (unsigned)incomingSettings.warn>1 || (unsigned)incomingSettings.symbols>1 ||
        (unsigned)incomingSettings.major>65535 || (unsigned)incomingSettings.minor>65535 || (unsigned)incomingSettings.patch>65535 ||
        (unsigned)incomingSettings.optimize>2 || (unsigned)incomingSettings.strict>1 || !valid_export(incomingSettings.name)) {
        note(L"Invalid project settings"); return;
    }
    if (!tail || count<1 || count>INT_MAX/3 || start<1 || start>count) { note(L"Invalid project"); return; }
    /* A malformed header must not force allocation for missing siblings. */
    Document *incoming=NULL;
    int loaded=0;
    static wchar_t scratch[CAP];
    for (int n=0;n<count;n++) {
        file_for(file,base,n,0);
        if (n && !(buf=read_layout(file))) goto invalid;
        if(!n || !(n&(n-1))) {
            size_t cap=n?min(count,n*2):1;
            Document *more=realloc(incoming,cap*sizeof *more);
            if(!more) goto invalid;
            incoming=more;
        }
        incoming[n]=(Document){0};
        loaded++;
        if (!parse(buf,&incoming[n].layout)) goto invalid;
        for (int k=0;k<2;k++) {
            file_for(file,base,n,k+1);
            if (!read_file(file,scratch) || !(incoming[n].code[k]=_wcsdup(scratch))) goto invalid;
        }
    }
    if(!reserve_controls(&doc,incoming[start-1].layout.count)) goto invalid;
    reference_reset();
    hostFile=-1; release_pages(pages,forms); pages=incoming; settings=incomingSettings;
    wcscpy(path,base); forms=count; first=start; load_page(start-1,0); reset_view(); return;
invalid:
    release_pages(incoming,loaded); note(L"Missing or invalid project files. Current project unchanged.");
}
/* Reuse a successful, unchanged, self-contained build during this session only. */
static int cached,cacheMode,identical;
static FILETIME stamps[11];
static int inputs_match(int rememberTimes) {
    PCWSTR deps[]={L"runtime.c",L"controls.inc",L"visualc.manifest",L"compile.cmd",L"toolchain.cmd",L"build.c",L"binding.c",L"activex.c",L"theme.inc",NULL,NULL};
    wchar_t exe[180],pdb[180];
    swprintf_s(exe,180,L"%s\\App.exe",jobdir); swprintf_s(pdb,180,L"%s\\App.pdb",jobdir);
    deps[9]=exe; deps[10]=pdb;
    for (int j=0;j<10+debugBuild;j++) {
        WIN32_FILE_ATTRIBUTE_DATA data;
        if (!GetFileAttributesExW(deps[j],GetFileExInfoStandard,&data)) return 0;
        if (rememberTimes) stamps[j]=data.ftLastWriteTime;
        else if (CompareFileTime(&stamps[j],&data.ftLastWriteTime)) return 0;
    }
    return 1;
}
static int snapshot(PCWSTR name,PCWSTR text) {
    static wchar_t prior[CAP];
    if(!text) return 0;
    if (identical && read_file(name,prior) && !wcscmp(prior,text)) return 1;
    identical=0; return write_file(name,text);
}
static void start_build(int);
#include "self.inc"
/* The worker uses the snapshot captured by start_build. It posts completion
   rather than touching controls. The UI thread collects the exit status. */
static DWORD WINAPI worker(void *arg) {
    (void)arg;
    DWORD result=0;
    if (buildKind==3) result=build_project(hostTarget);
    else if (buildKind) result=build_project(buildKind==1?"next":"verify");
    else if (!identical) result=build_workspace(GetCurrentProcessId(),buildCount,buildFirst,debugBuild,&buildSettings);
    PostMessageW(frame,WM_APP+15,0,0);
    return result;
}
static int buildOnly;
/* Kind zero builds the user project, 1 and 2 advance the bootstrap chain,
   and 3 builds an isolated IDE child. For applications, reuse a binary only
   when its inputs match and there are no untracked include dependencies. */
static void start_build(int kind) {
    if (job) return;
    if (child && WaitForSingleObject(child,0)==WAIT_TIMEOUT && !kind) {
        note(L"Close the running app before starting a new build"); return;
    }
    if (child && !kind) { CloseHandle(child); child=NULL; }
    if (!kind) {
        if(!store_page()) return;
        identical=cached && buildCount==forms && buildFirst==first && cacheMode==debugBuild && inputs_match(0);
        cached=0; buildSettings=settings; buildCount=forms; buildFirst=first;
        for (int i=0;i<forms && identical;i++) {
            PCWSTR src=pages[i].code[0];
            if (wcsncmp(src,L"#include \"Main.ui.h\"",_countof(L"#include \"Main.ui.h\"")-1) || wcschr(src+1,L'#') || wcschr(pages[i].code[1],L'#')) identical=0;
        }
        wchar_t dest[200],dir[160];
        CreateDirectoryW(jobdir,NULL);
        for (int n=0;n<forms;n++) {
            swprintf_s(dir,160,L"%s\\F%d",jobdir,n+1);
            CreateDirectoryW(dir,NULL);
            for (int j=0;j<3;j++) {
                if (j==1) swprintf_s(dest,200,L"%s\\Form%d.c",dir,n+1);
                else swprintf_s(dest,200,L"%s\\%s",dir,j?L"state.h":L"Main.form");
                if (!snapshot(dest,j?pages[n].code[j-1]:serialize_page(&pages[n].layout))) {
                    note(L"Cannot write build snapshot"); return;
                }
            }
        }
        swprintf_s(dest,200,L"%s\\output.txt",jobdir); DeleteFileW(dest);
    }
    buildKind=kind; showlog=0; arrange();
    job=CreateThread(NULL,0,worker,NULL,0,NULL);
    if (job) { SetTimer(frame,42,500,NULL); note(kind?L"Rebuilding VisualC…":L"Compiling form and source…"); }
    else note(L"Cannot start build");
}
void run_click(Main *m) { (void)m; start_build(0); }
void build_click(Main *m) {
    (void)m;
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(NULL,exe,MAX_PATH);
    start_build(wcsstr(exe,L"\\next\\")?2:1);
}
static void poll_build(void) {
    if (!job || WaitForSingleObject(job,5)!=WAIT_OBJECT_0) return;
    DWORD result=1;
    GetExitCodeThread(job,&result); CloseHandle(job); job=NULL; KillTimer(frame,42);
    if(buildKind==3) { host_finished(result); return; }
    if (buildKind) {
        note(result?L"IDE build failed. Close the target executable and retry.":
            buildKind==1?L"Built build/next/VisualC.exe":L"Built build/verify/VisualC.exe"); return;
    }
    wchar_t dest[200];
    if (result) {
        buildOnly=debugBuild=0;
        static wchar_t logbuf[CAP];
        swprintf_s(dest,200,L"%s\\output.txt",jobdir);
        SetWindowTextW(output,read_file(dest,logbuf)?logbuf:L"Form generation failed. Check the control names and layout.");
        showlog=!!options.autoOutput; arrange(); note(L"Build failed    •    Esc closes diagnostics"); return;
    }
    cacheMode=debugBuild; cached=inputs_match(1);
    if(!buildSettings.strict && !identical) {
        static wchar_t buildLog[CAP];
        swprintf_s(dest,200,L"%s\\output.txt",jobdir);
        SetWindowTextW(output,read_file(dest,buildLog)?buildLog:L"Build succeeded.");
    } else SetWindowTextW(output,identical?L"Unchanged project. Reused this session’s build.":L"Build succeeded.");
    swprintf_s(dest,200,L"%s\\App.exe",jobdir);
    if (debugBuild) { debugBuild=0; launch_debug(); return; }
    if (buildOnly) {
        buildOnly=0;
        wchar_t target[MAX_PATH]; swprintf_s(target,MAX_PATH,L"%s.exe",settings.name);
        OPENFILENAMEW of={sizeof of}; of.hwndOwner=frame;
        of.lpstrFilter=L"Windows application\0*.exe\0"; of.lpstrDefExt=L"exe";
        of.lpstrFile=target; of.nMaxFile=MAX_PATH; of.Flags=OFN_NOCHANGEDIR|OFN_OVERWRITEPROMPT;
        if (GetSaveFileNameW(&of)) {
            if(!CopyFileW(dest,target,FALSE)) { note(L"Export failed"); return; }
            if(buildSettings.symbols) {
                wchar_t symbols[MAX_PATH];
                swprintf_s(dest,200,L"%s\\App.pdb",jobdir);
                if(wcslen(target)>MAX_PATH-6) { note(L"Exported app. Symbol path too long."); return; }
                wcscpy(symbols,target); wcscat(symbols,L".pdb");
                if(!CopyFileW(dest,symbols,TRUE)) { note(L"App exported. Symbol file already exists or cannot be written."); return; }
            }
            note(L"Application exported");
        }
        else note(L"Export canceled");
        return;
    }
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if (!CreateProcessW(dest,NULL,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)) { note(L"Launch failed"); return; }
    CloseHandle(pi.hThread); child=pi.hProcess; SetTimer(frame,43,300,NULL); note(L"Running    •    Close the application window to run again");
}
