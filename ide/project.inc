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
static int flush_extra(void);
static int store_page(void) {
    capture_source();
    if(!flush_extra()) { note(L"Not enough memory to save source."); return 0; }
    if(!copy_design(&pages[active].layout,&doc)) { note(L"Cannot snapshot this form."); return 0; }
    if(page_code(pages+active,source[0],source[1])) return 1;
    note(L"Not enough memory to save source.");
    return 0;
}
static void load_page(int n,int tab) {
    if(!copy_design(&doc,&pages[n].layout)) { note(L"Out of memory loading form."); return; }
    clear_stack(undo,&nu); clear_stack(redo,&nr); reset_editors();
    active=n; view=0; tool=-1; outlineStart=0;
    wcscpy(source[0],pages[n].code[0]); wcscpy(source[1],pages[n].code[1]);
    switch_view(tab); title(); sync_props(); redraw();
}
static void goto_page(int n,int tab) {
    if (n<0 || n>=forms) return;
    if (n==active) { switch_view(tab); return; }
    if(store_page()) load_page(n,tab);
}
static PCWSTR starter(void) { return options.friendly?L"#include \"Main.ui.h\"\r\n#include \"vb.h\"\r\n":L"#include \"Main.ui.h\"\r\n"; }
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
    if(!page_code(p,starter(),L"typedef struct { unsigned count; } MainState;\r\n")) { note(L"Cannot allocate form source."); return; }
    forms++; dirty=1; load_page(forms-1,0);
    note(L"Use ui_show(form number) in a handler to open this form.");
}
static void file_for(wchar_t *dest,PCWSTR base,int n,int i) {
    if (!n) { sibling(dest,base,i); return; }
    wcscpy(dest,base);
    swprintf_s(wcsrchr(dest,L'.'),MAX_PATH-(wcsrchr(dest,L'.')-dest),L".Form%d%s",n+1,ext[i]);
}

/* Renumbers the forms behind the removed one. Saving deletes the files
   of the last number, after the remaining forms have moved down. */
typedef struct { int page,line; } StopPoint;
static StopPoint breaks[64];
static int nbreak;
static void remove_form(void) {
    if(forms<2) { note(L"A project needs at least one form."); return; }
    wchar_t text[260];
    swprintf_s(text,260,L"Remove Form%d (%s) and its code? Later forms move down one number, so update their ui_show calls. This cannot be undone.",active+1,doc.title);
    if(vc_message(frame,text,L"Remove form",MB_YESNO|MB_DEFBUTTON2)!=IDYES || !store_page()) return;
    int gone=active;
    free_page(pages+gone);
    memmove(pages+gone,pages+gone+1,(forms-gone-1)*sizeof *pages);
    forms--;
    if(first>gone+1 || first>forms) first--;
    int n=0;
    for(int i=0;i<nbreak;i++) if(breaks[i].page!=gone) {
        breaks[n]=breaks[i];
        if(breaks[n].page>gone) breaks[n].page--;
        n++;
    }
    nbreak=n; dirty=1;
    load_page(min(gone,forms-1),0); title();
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
/* One table drives reading and writing of the optional property lines. */
typedef struct { PCWSTR key; size_t at; int limit; } Setting; /* limit 0 marks a handler name, a negative one text. */
static const Setting widgetSettings[]={
#define PROP_NUMBER(key,field,largest) {VC_WIDEN(#key),offsetof(Widget,field),largest},
#define PROP_TEXT(key,field,room) {VC_WIDEN(#key),offsetof(Widget,field),-room},
#define PROP_EVENT(key,field) {VC_WIDEN(#key),offsetof(Widget,field),0},
#include "../properties.def"
};
static const Setting formSettings[]={
#define FORM_NUMBER(key,field,largest) {VC_WIDEN(#key),offsetof(Design,field),largest},
#define FORM_TEXT(key,field,room) {VC_WIDEN(#key),offsetof(Design,field),-room},
#define FORM_EVENT(key,field) {VC_WIDEN(#key),offsetof(Design,field),0},
#include "../properties.def"
};
static size_t write_settings(wchar_t *out,size_t room,const Setting *table,int count,const void *owner) {
    size_t n=0;
    for(int i=0;i<count;i++) {
        const char *at=(const char *)owner+table[i].at;
        if(table[i].limit<0) {
            /* Spaces separate settings, so text writes them as %20. */
            PCWSTR s=(PCWSTR)at;
            if(!*s) continue;
            n+=swprintf_s(out+n,room-n,L"%s%s=",n?L" ":L".",table[i].key);
            for(;*s;s++) if(*s==' ' || *s=='%') n+=swprintf_s(out+n,room-n,L"%%%02X",*s); else if(*s>32) out[n++]=*s;
            out[n]=0;
        } else if(table[i].limit) {
            int value=*(const int *)at;
            if(value) n+=swprintf_s(out+n,room-n,L"%s%s=%d",n?L" ":L".",table[i].key,value);
        } else if(*(const wchar_t *)at) n+=swprintf_s(out+n,room-n,L"%s%s=%s",n?L" ":L".",table[i].key,(const wchar_t *)at);
    }
    if(n) n+=swprintf_s(out+n,room-n,L"\r\n");
    return n;
}
static int read_settings(wchar_t *row,const Setting *table,int count,void *owner) {
    wchar_t *ctx;
    for(wchar_t *t=wcstok_s(row,L" ",&ctx);t;t=wcstok_s(NULL,L" ",&ctx)) {
        wchar_t *v=wcschr(t,'=');
        if(!v) return 0;
        *v++=0;
        int i=0;
        while(i<count && wcscmp(table[i].key,t)) i++;
        if(i==count) return 0;
        char *at=(char *)owner+table[i].at;
        if(table[i].limit<0) {
            wchar_t *to=(wchar_t *)at; int used=0;
            for(;*v;v++) {
                unsigned c=*v;
                if(c=='%') {
                    if(!iswxdigit(v[1]) || !iswxdigit(v[2])) return 0;
                    wchar_t hex[3]={v[1],v[2],0}; c=wcstoul(hex,NULL,16); v+=2;
                    if(c<32) return 0;
                }
                if(++used>=-table[i].limit) return 0;
                *to++=(wchar_t)c;
            }
            *to=0;
        } else if(table[i].limit) {
            if(!*v || wcslen(v)>8 || v[wcsspn(v,L"0123456789")] || _wtoi(v)>table[i].limit) return 0;
            *(int *)at=_wtoi(v);
        } else {
            if(wcslen(v)>=64 || !valid_id(v)) return 0;
            wcscpy((wchar_t *)at,v);
        }
    }
    return 1;
}
/* The form compiler owns the menu grammar. Check one line with it. */
static int check_menu_line(PCWSTR text,MenuLine *out) {
    char bytes[900];
    if(wcslen(text)>290 || !WideCharToMultiByte(CP_UTF8,0,text,-1,bytes,sizeof bytes,NULL,NULL)) return 0;
    return menu_line(bytes,out);
}
typedef struct { wchar_t name[64]; wchar_t *text; int open; } Extra; /* open marks a visible tab. */
static Extra *extras;
static int extraCount,extraActive=-1,extraRevision;
static int closedTabs; /* One bit for each form file without a tab. */
static void open_extra(int);
static wchar_t parsedFiles[4096]; /* File rows of the last parsed form. */
static wchar_t *serialize_page(const Design *page) {
    /* Reserve the actual string lengths plus numeric fields and separators. */
    size_t needed=2200+4*wcslen(page->menu)+80*(size_t)extraCount;
    for(int j=0;j<page->count;j++) {
        const Widget *a=page->controls+j;
        needed+=900+3*(wcslen(a->tip)+wcslen(a->tag)+wcslen(a->cue)+wcslen(a->face))+wcslen(a->focus)+wcslen(a->leave)+wcslen(a->twice)+wcslen(a->name)+wcslen(a->kind)+wcslen(a->anchor)+wcslen(a->binding)+wcslen(a->event)+wcslen(a->text);
    }
    if(!layout_space(needed)) return NULL;
    wchar_t *out=layoutText;
    size_t n=swprintf_s(out,needed,L"%s|1 %d %d %d %d %d %d %d %d %s %d %d %d %d %d %d%s\r\n",page->title,page->width,page->height,page->startX,page->startY,forms,first,settings.optimize,settings.strict,settings.name,settings.theme,settings.warn,settings.symbols,settings.major,settings.minor,settings.patch,page->descriptor);
    n+=write_settings(out+n,needed-n,formSettings,_countof(formSettings),page);
    for(PCWSTR at=page->menu;*at;) {
        int len=(int)wcscspn(at,L"\r\n");
        if(len) n+=swprintf_s(out+n,needed-n,L"! %.*s\r\n",len,at);
        at+=len; at+=wcsspn(at,L"\r\n");
    }
    if(hostFile<0 && page==&pages[0].layout) for(int i=0;i<extraCount;i++) n+=swprintf_s(out+n,needed-n,L"%% %s\r\n",extras[i].name);
    for (int j=0;j<page->count;j++) {
        const Widget *a=&page->controls[j];
        n+=swprintf_s(out+n,needed-n,L"%s %s %d %d %d %d %s%s%s %s %s\r\n",
            a->kind,a->name,a->x,a->y,a->w,a->h,a->anchor,*a->binding?L":":L"",a->binding,a->event,a->text);
        n+=write_settings(out+n,needed-n,widgetSettings,_countof(widgetSettings),a);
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
    *parsedFiles=0;
    while ((row=wcstok_s(NULL,L"\r\n",&ctx))) {
        if(*row=='!') {
            MenuLine item;
            row+=1+(row[1]==' ');
            if(!check_menu_line(row,&item) || (!*d->menu && item.level) || wcslen(d->menu)+wcslen(row)+3>MENU_TEXT) return 0;
            wcscat(d->menu,row); wcscat(d->menu,L"\r\n"); continue;
        }
        if(*row=='%') {
            row+=1+(row[1]==' ');
            if(wcslen(row)>63 || wcslen(parsedFiles)+wcslen(row)+2>_countof(parsedFiles)) return 0;
            wcscat(parsedFiles,row); wcscat(parsedFiles,L"|"); continue;
        }
        if(*row=='.') {
            if(d->count?!read_settings(row+1,widgetSettings,_countof(widgetSettings),d->controls+d->count-1):
                !read_settings(row+1,formSettings,_countof(formSettings),d)) return 0;
            continue;
        }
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
            a->anchor[wcsspn(a->anchor,L"xybr-")]) return 0;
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
static void load_project(PCWSTR base);
#include "files.inc"
static int save_project(int saveas) {
    if(hostFile>=0) return host_save();
    if(!store_page()) return 0;
    wchar_t base[MAX_PATH]={0},dest[MAX_PATH],which[MAX_PATH];
    if (!saveas) wcscpy(base,path);
    int chosen=!*base;
    if (chosen) {
        OPENFILENAMEW of={sizeof of};
        of.hwndOwner=frame; of.lpstrFilter=L"VisualC form\0*.form\0"; of.lpstrFile=base;
        of.nMaxFile=MAX_PATH-36; of.lpstrDefExt=L"form"; of.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
        if (!GetSaveFileNameW(&of)) return 0;
        if (!wcsrchr(base,L'.') || _wcsicmp(wcsrchr(base,L'.'),L".form")) { note(L"Use a .form extension"); return 0; }
        if(host_document(base)>=0) {
            note(L"Choose a project name outside the IDE source files."); return 0;
        }
        if(_wcsicmp(base,path)) for (int j=0;j<project_files();j++) {
            if(!project_name(dest,base,j)) { note(L"The project path is too long."); return 0; }
            if (GetFileAttributesW(dest)==INVALID_FILE_ATTRIBUTES) continue;
            if (vc_message(frame,L"Replace the existing form, C and state files for this project?",L"VisualC",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return 0;
            break;
        }
    }
    int same=!_wcsicmp(base,path);
    if(same && disk_changed(which)) {
        wchar_t text[MAX_PATH+160];
        swprintf_s(text,_countof(text),L"%s was changed by another program since you opened it. Overwrite it with your version?",wcsrchr(which,L'\\')?wcsrchr(which,L'\\')+1:which);
        if(vc_message(frame,text,L"File changed on disk",MB_YESNO|MB_DEFBUTTON2)!=IDYES) { note(L"Not saved. Save As keeps both versions."); return 0; }
    }
    if(!write_project(base)) {
        vc_message(frame,rollbackFailed?L"Could not save, and another program blocked restoring some files. Their previous versions end in .bak and a number beside the project. Your work is still open here.":
            L"Could not save. The files on disk are unchanged. Check permissions and available disk space.",L"VisualC",MB_ICONERROR);
        return 0;
    }
    if(same) for(int n=forms;n<savedForms;n++) for(int i=0;i<3;i++) { file_for(dest,base,n,i); DeleteFileW(dest); }
    wcscpy(path,base); savedForms=forms; remember_disk(base); forget_recovery();
    if(chosen) recent_project(base);
    dirty=0; title(); note(L"Saved layout, C source and state header"); return 1;
}
void save_click(Main *m) { (void)m; save_project(0); }
int can_close(Main *m) {
    (void)m;
    if (debugging()) { note(L"Stop debugging first"); return 0; }
    if (job) { note(L"Wait for the current build, or press Shift+F5 to cancel it"); return 0; }
    if (!dirty) return 1;
    int a=vc_message(frame,L"Save changes to this project?",L"VisualC",MB_YESNOCANCEL);
    return a==IDNO || (a==IDYES && save_project(0));
}
static void reset_view(void) {
    clear_breakpoints();
    clear_stack(undo,&nu); clear_stack(redo,&nr);
    reset_editors();
    dirty=view=showlog=closedTabs=0; tool=-1; zoom=100;
    title(); sync_props(); switch_view(0);
}
void new_click(Main *m) {
    if (!can_close(m)) return;
    Document *one=calloc(1,sizeof *pages);
    if (!one) return;
    reference_reset();
    hostFile=-1; release_pages(pages,forms); pages=one;
    release_extras(extras,extraCount); extras=NULL; extraCount=0; extraActive=-1;
    remember_disk(NULL); savedForms=0; forget_recovery();
    active=0; forms=first=1; settings=(Settings){0,1,L"Application",0,0,0,1};
    free(doc.controls);
    doc=(Design){.width=480,.height=320,.sel=-1,.title=L"Main"};
    *path=0;
    wcscpy(source[0],starter());
    wcscpy(source[1],L"typedef struct {\r\n    unsigned count;\r\n} MainState;\r\n");
    reset_view();
}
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
    if(!_wcsicmp(path,base)) recent_project(base);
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
    Extra *files=NULL;
    int loaded=0,fileCount=0;
    PCWSTR problem=L"Missing or invalid project files. Current project unchanged.";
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
        if(!n && !load_extras(base,&files,&fileCount)) { problem=L"A source file listed in the project is missing or invalid. Current project unchanged."; goto invalid; }
        for (int k=0;k<2;k++) {
            file_for(file,base,n,k+1);
            if (!read_file(file,scratch) || !(incoming[n].code[k]=_wcsdup(scratch))) goto invalid;
        }
    }
    if(!reserve_controls(&doc,incoming[start-1].layout.count)) goto invalid;
    reference_reset();
    hostFile=-1; release_pages(pages,forms); pages=incoming; settings=incomingSettings;
    release_extras(extras,extraCount); extras=files; extraCount=fileCount; extraActive=-1; extraRevision++;
    wcscpy(path,base); forms=count; first=start; load_page(start-1,0); reset_view();
    savedForms=forms; remember_disk(base); forget_recovery(); return;
invalid:
    release_pages(incoming,loaded); release_extras(files,fileCount); note(problem);
}
/* Reuse a successful, unchanged, self-contained build during this session only. */
static int cached,cacheMode,identical;
static FILETIME stamps[15];
static int inputs_match(int rememberTimes) {
    PCWSTR deps[]={L"runtime.c",L"controls.inc",L"visualc.manifest",L"compile.cmd",L"toolchain.cmd",L"build.c",L"binding.c",L"activex.c",L"theme.inc",L"compiler.cmd",L"vb.c",L"vb.h",L"box.inc",NULL,NULL};
    wchar_t exe[180],pdb[180];
    swprintf_s(exe,180,L"%s\\App.exe",jobdir); swprintf_s(pdb,180,L"%s\\App.pdb",jobdir);
    deps[13]=exe; deps[14]=pdb;
    for (int j=0;j<14+debugBuild;j++) {
        WIN32_FILE_ATTRIBUTE_DATA data;
        if (!GetFileAttributesExW(deps[j],GetFileExInfoStandard,&data)) return 0;
        if (rememberTimes) stamps[j]=data.ftLastWriteTime;
        else if (CompareFileTime(&stamps[j],&data.ftLastWriteTime)) return 0;
    }
    return 1;
}
/* Code with its own #include lines can depend on files that are not
   compared, so it is always compiled. The two lines of a new form are known. */
static int known_includes(PCWSTR src) {
    static const wchar_t own[]=L"#include \"Main.ui.h\"",functions[]=L"#include \"vb.h\"";
    if(wcsncmp(src,own,_countof(own)-1)) return 0;
    PCWSTR next=wcschr(src+1,L'#');
    if(next && !wcsncmp(next,functions,_countof(functions)-1)) next=wcschr(next+1,L'#');
    return !next;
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
static int buildOnly,canceling;
static wchar_t runFolder[MAX_PATH];
/* Copy pictures beside the generated form. Each becomes a resource, so an
   exported application does not need the original file. A picture missing
   now is still looked up by its path when the application runs. */
static int snapshot_images(PCWSTR dir,const Design *page) {
    wchar_t file[MAX_PATH],dest[220];
    WIN32_FIND_DATAW item;
    swprintf_s(dest,220,L"%s\\img*.dat",dir);
    HANDLE find=FindFirstFileW(dest,&item);
    if(find!=INVALID_HANDLE_VALUE) {
        do {
            int i=_wtoi(item.cFileName+3);
            int k=i<page->count?type_of(page->controls[i].kind):-1;
            if((k==9 || k==10) && image_path(file,page->controls[i].text)) continue;
            swprintf_s(dest,220,L"%s\\%s",dir,item.cFileName); DeleteFileW(dest); identical=0;
        } while(FindNextFileW(find,&item));
        FindClose(find);
    }
    for(int i=0;i<page->count;i++) {
        int k=type_of(page->controls[i].kind);
        if((k!=9 && k!=10) || !image_path(file,page->controls[i].text)) continue;
        WIN32_FILE_ATTRIBUTE_DATA a,b;
        swprintf_s(dest,220,L"%s\\img%d.dat",dir,i);
        if(GetFileAttributesExW(file,GetFileExInfoStandard,&a) && GetFileAttributesExW(dest,GetFileExInfoStandard,&b) &&
           a.nFileSizeLow==b.nFileSizeLow && !CompareFileTime(&a.ftLastWriteTime,&b.ftLastWriteTime)) continue;
        identical=0;
        if(!CopyFileW(file,dest,FALSE)) return 0;
        SetFileAttributesW(dest,FILE_ATTRIBUTE_NORMAL);
    }
    return 1;
}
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
        for(int n=0;n<forms;n++) for(int i=0;i<pages[n].layout.count;i++) {
            const Widget *a=pages[n].layout.controls+i;
            if(usable_id(a->name) && (*a->event=='-' || usable_id(a->event))) continue;
            wchar_t text[200];
            swprintf_s(text,200,L"Rename %s on Form%d. Windows headers already use this name.",usable_id(a->name)?a->event:a->name,n+1);
            note(text); return;
        }
        identical=cached && buildCount==forms && buildFirst==first && cacheMode==debugBuild && inputs_match(0);
        cached=0; buildSettings=settings; buildCount=forms; buildFirst=first;
        for (int i=0;i<forms && identical;i++) {
            PCWSTR src=pages[i].code[0];
            if (!known_includes(src) || wcschr(pages[i].code[1],L'#')) identical=0;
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
            if(!snapshot_images(dir,&pages[n].layout)) { note(L"Cannot copy a picture into the build"); return; }
        }
        swprintf_s(dir,160,L"%s\\extra",jobdir);
        if(!snapshot_extras(dir)) { note(L"Cannot write project source files"); return; }
        static wchar_t names[64*256]; *names=0;
        for(int i=0;i<extraCount;i++) { wcscat(names,extras[i].name); wcscat(names,L"\n"); }
        swprintf_s(dest,200,L"%s\\extra.lst",jobdir);
        if(!snapshot(dest,names)) { note(L"Cannot write build snapshot"); return; }
        if(!project_folder(runFolder)) *runFolder=0;
        swprintf_s(dest,200,L"%s\\output.txt",jobdir); if(!identical) DeleteFileW(dest);
    }
    canceling=0;
    buildKind=kind; showlog=0; arrange();
    job=CreateThread(NULL,0,worker,NULL,0,NULL);
    if (job) { SetTimer(frame,42,500,NULL); note(kind?L"Rebuilding VisualC…":L"Compiling form and source…    •    Shift+F5 cancels"); }
    else note(L"Cannot start build");
}
void run_click(Main *m) { (void)m; if(options.saveRun && *path && dirty && !save_project(0)) return; start_build(0); }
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
    if(canceling) {
        canceling=buildOnly=debugBuild=0; cached=0;
        SetWindowTextW(output,L"Build canceled."); note(L"Build canceled"); return;
    }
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
    if (!CreateProcessW(dest,NULL,NULL,NULL,FALSE,0,NULL,*runFolder?runFolder:NULL,&si,&pi)) { note(L"Launch failed"); return; }
    CloseHandle(pi.hThread); child=pi.hProcess; SetTimer(frame,43,300,NULL); note(L"Running    •    Close the application window to run again");
}
