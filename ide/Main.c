#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <richedit.h>
#include <wctype.h>
#include <wchar.h>
#include <stddef.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <psapi.h>
#include <wincodec.h>
#include "../smooth.inc"
#include "Main.ui.h"
#include "build.h"
#include "version.h"

/* The shell and the generator share symbolic command IDs. The generated
   header only holds immutable data, never the user's editable C handlers. */
#include "command_ids.h"
typedef struct { int id; PCWSTR name,key; int w,h; } Action;
struct Menu { PCWSTR name; int width; const Action *actions; };
typedef struct { int x,y,w,h; PCWSTR text; } Slot;
#include "extensions.h"
typedef struct { int action,tool,anchor; Slot box; int controlId; } ExtItem;
typedef struct {
    int kind,index,count;
    Slot box;
    const ExtItem *fields;
    const Action *actions;
    int role,identity;
} ExtSpec;
#include "designer.h"
/* The last two lists are reserved for designer and editor context menus. */
enum { MENU_COUNT=_countof(menus)-2 };
static const ExtSpec **extraPane,**extraBar,**paneSpec,*rootSpec,*editorSpec;
static int *barHidden;
static int designer_notify(const ExtSpec *,WPARAM,LPARAM);
#define COMMAND(key,id,label,shortcut,help) {VC_WIDEN(#key),{id,VC_WIDEN(label),VC_WIDEN(shortcut)},VC_WIDEN(#id),VC_WIDEN(help)},
static const struct CommandInfo { PCWSTR key; Action action; PCWSTR symbol,help; } catalog[]={
#include "commands.def"
};
#undef COMMAND
static void flat(HDC,int,int,int,int,int,int);
static int command_surface(void);
static int design_kind(void);
static int surface_kind(void);

/* Each live document owns its widget vector. No HWNDs are serialized. */
enum { DEPTH=40, CAP=262144, PROPS=9 };
typedef struct {
    wchar_t kind[16], name[64], text[220], anchor[8], event[64];
    int x,y,w,h;
    wchar_t binding[112];
    /* Optional settings, stored on a second line that starts with a dot. */
#define PROP_NUMBER(key,field,largest) int field;
#define PROP_TEXT(key,field,room) wchar_t field[room];
#define PROP_EVENT(key,field) wchar_t field[64];
#include "../properties.def"
    /* None of these is saved: part of a multiple selection, the page of a tab
       control on view, and its place when the controls on it last followed. */
    int picked,turned,lastX,lastY;
} Widget;
enum { S_DISABLED=1, S_HIDDEN=2, S_READONLY=4, S_BOLD=8, MENU_TEXT=4096 };
typedef struct {
    int width,height,count,sel,startX,startY;
    wchar_t title[64];
    wchar_t descriptor[96];
#define FORM_NUMBER(key,field,largest) int field;
#define FORM_TEXT(key,field,room) wchar_t field[room];
#define FORM_EVENT(key,field) wchar_t field[64];
#include "../properties.def"
    wchar_t menu[MENU_TEXT];
    Widget *controls;
    size_t capacity;
} Design;
static const struct Tool { PCWSTR type,base,caption,event; int w,h; } tools[]={
    {L"Button",L"button",L"Button",L"click",112,36},
    {L"Label",L"label",L"Label",L"click",112,28},
    {L"TextBox",L"text",L"",L"change",160,30},
    {L"CheckBox",L"check",L"CheckBox",L"click",144,28},
    {L"Radio",L"radio",L"Option",L"click",144,28},
    {L"ComboBox",L"combo",L"First|Second|Third",L"change",152,30},
    {L"ListBox",L"list",L"First|Second|Third",L"change",152,104},
    {L"Edit",L"memo",L"",L"change",192,100},
    {L"Frame",L"frame",L"Group",L"click",200,120},
    {L"PictureBox",L"picture",L"",L"click",152,112},
    {L"Image",L"image",L"",L"click",100,80},
    {L"HScrollBar",L"hscroll",L"50",L"change",160,20},
    {L"VScrollBar",L"vscroll",L"50",L"change",20,140},
    {L"Timer",L"timer",L"1000",L"tick",96,32},
    {L"DriveListBox",L"drive",L"",L"change",180,30},
    {L"DirListBox",L"directory",L".",L"change",184,120},
    {L"FileListBox",L"files",L"*.*",L"change",184,120},
    {L"Shape",L"shape",L"Ellipse",L"click",112,80},
    {L"Line",L"line",L"",L"click",144,24},
    {L"Data",L"data",L"First|Second|Third",L"change",208,32},
    {L"OLE",L"ole",L"",L"change",184,100},
    {L"ActiveX",L"activex",L"",L"event",192,80},
    {L"TabControl",L"tabs",L"General|Details",L"change",320,200},
    {L"ProgressBar",L"progress",L"40",L"click",200,20},
    {L"Slider",L"slider",L"40",L"change",200,32},
    {L"NumberBox",L"number",L"1",L"change",112,32},
    {L"DatePicker",L"date",L"",L"change",152,32},
    {L"Calendar",L"calendar",L"",L"change",248,232},
    {L"ListView",L"listview",L"Ann;31|Ben;28",L"change",280,160},
    {L"TreeView",L"tree",L"Fruit|>Apple|>Pear|Vegetables|>Carrot",L"change",200,160},
    {L"RichTextBox",L"rich",L"",L"change",280,140},
    {L"LinkLabel",L"link",L"Open the web page",L"click",152,28},
    {L"StatusBar",L"statusbar",L"Ready|Line 1",L"click",320,28}
};
#define NT ((int)_countof(tools))
/* Positions in this list that the designer treats in a special way. */
enum { KT_TABS=22, KT_PROGRESS, KT_SLIDER, KT_NUMBER, KT_DATE, KT_CALENDAR, KT_LIST, KT_TREE, KT_RICH, KT_LINK, KT_STATUS };
static Main *app;
static HWND labels[PROPS],heading,hint;
enum { TOOLS, PROJECT, PROPERTIES, LAYOUT, FIRST_PANE, PANELS=FIRST_PANE+customPaneCount };
static HWND frame,canvas,prop[PROPS],output,header,*pane;
static int *floating,*hidden,*stowed,fullWidth,toolbar=1,zoomMode=100;
static int closed; /* No project is open. */
void set_theme(Main *,int);
void theme_window(HWND);
#include "preferences.inc"
void theme_click(Main *m) { options.theme=(options.theme+1)%3; preferences(1); set_theme(m,(int)options.theme); }
static int vc_message(HWND,PCWSTR,PCWSTR,UINT);
static void check_updates(int manual);
static void popup(int index,int x,int y);
static void command(int cmd);
static void designer_handler(int slot);
static void place(HWND,int,int,int,int,int);
static COLORREF blend(COLORREF,COLORREF,int);
static int track_menu(HMENU menu,UINT flags,int x,int y);
static void commit(int);
static void metrics(void);
static Design doc,*undo[DEPTH],*redo[DEPTH],before;
static int nu,nr,dirty,view,loading,drag,tool=-1,hot=-1,grid=8,selectedProp=-1;
static int projectFold;
static int outlineStart,menuHot=-1,barHot=-1,fullHeight,cw,ch,ox,oy,sx,sy,mx,my,zoom=100;
static HFONT ui,bold;
static COLORREF ink,panel,back,tile,blue,muted,line;
static UINT scale;
/* Form code, state header and the open additional source file. */
static wchar_t *source[3],path[MAX_PATH],jobdir[128];
static int sourceStamp[3];
static HWND editors[3];
static int editorStale[3]={1,1,1};
typedef struct { Design layout; wchar_t *code[2],file[64]; int fold; } Document; /* file is a name of its own, without ending. */
static Document *pages;
static int active,forms=1,first=1,buildCount,buildFirst,debugBuild;
static void highlight(void);
static void paint_gutter(HDC);
static void click_gutter(int,int);
static int breakpoint_row(void);
static void reset_editor(void);
static void reference_reset(void);
/* The lists above the code and the marks below mistakes. */
static int textVersion;
static int nav_height(void) { return view && options.lists?32:0; }
static void nav_soon(void) { if(view) SetTimer(frame,62,60,NULL); }
static void choose_navigation(int which);
static void draw_navigation(const DRAWITEMSTRUCT *);
static void paint_navigation(HDC);
static int in_badge(int x,int y);
static int row_start(int row);
static void forget_problems(void);
static void fix_problem(void);
static void open_help(PCWSTR topic);
static void help_here(void);
static int browse_word(void);
static void next_problem(void);
static void open_lessons(void);
static int navLine=-1,lessonRan;
static void editor_hover(HWND,LPARAM);
static HWND navObject,navEvent;
static const struct FunctionHelp { PCWSTR name,group,syntax,params,returns,help,example,see; } functionHelp[]={
#define FUNCTION(name,group,syntax,params,returns,help,example,see) {VC_WIDEN(#name),VC_WIDEN(group),VC_WIDEN(syntax),VC_WIDEN(params),VC_WIDEN(returns),VC_WIDEN(help),VC_WIDEN(example),VC_WIDEN(see)},
#include "../functions.def"
};
static const struct FunctionHelp *function_help(PCWSTR name) {
    for(size_t i=0;i<_countof(functionHelp);i++) if(!wcscmp(functionHelp[i].name,name)) return functionHelp+i;
    return NULL;
}
static void clear_breakpoints(void);
static int debugging(void);
static void launch_debug(void);
static HWND completion;
static HANDLE job,child;
static int buildKind,showlog;
static void sync_props(void);
static void arrange(void);
static int hostFile=-1,lastDesign;
static void toggle_panel(int,int);
static void host_open(int);
static int plain(void);
static int fits_project(PCWSTR function);
static void page_file(wchar_t *,size_t,int kind,int page,int part);
static int host_save(void);
static void switch_view(int next);
static void set_view(int next);
static void open_event(void);
static void changed(void);
static void select_item(int i);
static void note(PCWSTR s) {
    wchar_t prior[512]; GetWindowTextW(app->status,prior,512);
    if (wcscmp(prior,s)) SetWindowTextW(app->status,s);
}
static void *shell_memory(size_t n,size_t size) {
    void *p=calloc(n?n:1,size);
    if(!p) ExitProcess(ERROR_OUTOFMEMORY);
    return p;
}
static void redraw(void) { if (canvas) InvalidateRect(canvas,NULL,FALSE);
    if (header) InvalidateRect(header,NULL,FALSE);
    for(int i=0;pane && i<PANELS;i++) if(pane[i]) InvalidateRect(pane[i],NULL,FALSE); }
static int clamp(int n,int a,int b) { return max(a,min(n,b)); }
static int dip(int x) { return MulDiv(x,scale,96); }
static int logical(int x) { return MulDiv(x,96,scale); }
static int z(int x) { return MulDiv(x,zoom,100); }
static int unzoom(int x) { return MulDiv(x,100,zoom); }
static int snap(int x) { return (GetKeyState(VK_MENU)<0)?x:((x+grid/2)/grid)*grid; }
static Widget *current(void) { return doc.sel>=0?&doc.controls[doc.sel]:NULL; }
static int type_of(PCWSTR s) {
    for (int k=0;k<NT;k++) if (!wcscmp(s,tools[k].type)) return k;
    return -1;
}
static int valid_id(PCWSTR s) {
    wchar_t key[70]; swprintf_s(key,70,L" %s ",s);
    return s[0]>='a' && s[0]<='z' && !s[wcsspn(s,L"abcdefghijklmnopqrstuvwxyz0123456789_")] &&
        !wcsstr(L" state auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while ",key);
}
/* windows.h and the C library define these as macros. A control or event
   with such a name cannot compile, although older projects may contain it. */
static int usable_id(PCWSTR s) {
    wchar_t key[70];
    if(!valid_id(s)) return 0;
    swprintf_s(key,70,L" %s ",s);
    return !wcsstr(L" far near interface hyper cdecl pascal errno environ stdin stdout stderr main ",key);
}
static int taken(PCWSTR s,int skip) {
    for (int i=0;i<doc.count;i++) if (i!=skip && !wcscmp(doc.controls[i].name,s)) return 1;
    return 0;
}
/* Retain spare capacity only on active documents. A history entry is
   an exact-length copy. Popping it transfers ownership without copying. */
static int reserve_controls(Design *d,size_t needed) {
    if(needed<=d->capacity) return 1;
    if(needed>INT_MAX || needed>SIZE_MAX/sizeof(Widget)) return 0;
    size_t cap=max(needed,d->capacity+d->capacity/2+8);
    Widget *items=realloc(d->controls,cap*sizeof *items);
    if(!items) return 0;
    d->controls=items; d->capacity=cap;
    return 1;
}
static int copy_design(Design *dst,const Design *src) {
    if(!reserve_controls(dst,src->count)) return 0;
    Widget *items=dst->controls;
    size_t capacity=dst->capacity;
    *dst=*src; dst->controls=items; dst->capacity=capacity;
    if(src->count) memcpy(items,src->controls,src->count*sizeof *items);
    return 1;
}
static void move_design(Design *dst,Design *src) {
    free(dst->controls); *dst=*src; *src=(Design){.sel=-1};
}
static int same_design(const Design *a,const Design *b) {
#define FORM_NUMBER(key,field,largest) if(a->field!=b->field) return 0;
#define FORM_TEXT(key,field,room) if(wcscmp(a->field,b->field)) return 0;
#define FORM_EVENT(key,field) if(wcscmp(a->field,b->field)) return 0;
#include "../properties.def"
    return a->count==b->count && a->width==b->width && a->height==b->height &&
        a->sel==b->sel && a->startX==b->startX && a->startY==b->startY &&
        !wcscmp(a->menu,b->menu) &&
        !wcscmp(a->title,b->title) && !wcscmp(a->descriptor,b->descriptor) &&
        (!a->count || !memcmp(a->controls,b->controls,a->count*sizeof(Widget)));
}
static void discard(Design *d) { free(d->controls); free(d); }
static void clear_stack(Design **stack,int *n) {
    while(*n) discard(stack[--*n]);
}
static void push(Design **stack,int *n,const Design *value) {
    Design *entry=calloc(1,sizeof *entry);
    if(!entry || !copy_design(entry,value)) {
        free(entry); clear_stack(stack,n); note(L"Insufficient memory for undo history."); return;
    }
    if(*n==DEPTH) {
        discard(stack[0]); memmove(stack,stack+1,(DEPTH-1)*sizeof *stack); (*n)--;
    }
    stack[(*n)++]=entry;
}
static void pop(Design **stack,int *n) {
    Design *entry=stack[--*n];
    move_design(&doc,entry); free(entry);
}
/* Call once at the start of a logical edit. After the first new change,
   the previous redo branch no longer describes this document. */
static void settle_pages(void);
static void turn_to(int i);
static int batch; /* Several edits that share one undo entry. */
static void remember(void) { if(batch) return; push(undo,&nu,&doc); clear_stack(redo,&nr); }
static void title(void) {
    redraw();
    wchar_t buf[400];
    if(closed) { SetWindowTextW(frame,L"VisualC"); return; }
    swprintf_s(buf,400,L"%s%s   —   VisualC",dirty?L"* ":L"",*path?wcsrchr(path,L'\\')+1:doc.title);
    SetWindowTextW(frame,buf);
}
static void changed(void) { if(batch) return; settle_pages(); dirty=1; title(); sync_props(); redraw(); }
static void select_item(int i) {
    for(int j=0;j<doc.count;j++) doc.controls[j].picked=0;
    doc.sel=i; if(i>=0) turn_to(i);
    sync_props(); redraw();
}
/* The selected item leads a multiple selection. Alignment copies its edges
   and the property window shows its values. */
#include "pages.inc"
static int picked(int i) { return doc.sel>=0 && (i==doc.sel || doc.controls[i].picked); }
static int picks(void) {
    int n=0;
    for(int i=0;i<doc.count;i++) n+=picked(i);
    return n;
}
static void lead_item(int i) {
    if(current()) current()->picked=1;
    doc.sel=i; doc.controls[i].picked=1; sync_props(); redraw();
}
static void toggle_item(int i) {
    if(!picked(i)) { lead_item(i); return; }
    doc.controls[i].picked=0;
    if(i==doc.sel) {
        doc.sel=-1;
        for(int j=0;j<doc.count;j++) if(doc.controls[j].picked) doc.sel=j;
    }
    sync_props(); redraw();
}
void undo_click(Main *m) {
    if (view) { SendMessageW(m->source,WM_UNDO,0,0); return; }
    if (nu) { push(redo,&nr,&doc); pop(undo,&nu); changed(); }
}
void redo_click(Main *m) {
    if (view) { SendMessageW(m->source,EM_REDO,0,0); return; }
    if (nr) { push(undo,&nu,&doc); pop(redo,&nr); changed(); }
}
/* Toolbox drops, paste and Duplicate converge here. Preserve a copied
   control’s presentation and binding, but give it its own name and event. */
static void add(int k,int x,int y,const Widget *copy) {
    /* Duplicate may pass a pointer into the vector about to move. */
    Widget saved;
    if(copy) { saved=*copy; copy=&saved; }
    if(!reserve_controls(&doc,(size_t)doc.count+1)) { note(L"Out of memory adding control"); return; }
    if((surface_kind()==EXT_PANE || surface_kind()==EXT_ROOT || surface_kind()==EXT_EDITOR) && k>7) { note(L"Dock windows support Button through Multiline."); return; }
    if(command_surface() && k>1) { note(L"Use Button for an action or Label for a separator."); return; }
    remember();
    const struct Tool *t=&tools[k];
    Widget *a=&doc.controls[doc.count];
    *a=(Widget){0};
    if (copy) *a=*copy;
    else {
        wcscpy(a->kind,t->type); wcscpy(a->text,t->caption);
        wcscpy(a->anchor,L"-"); a->w=t->w; a->h=t->h;
    }
    if(!copy && surface_kind() && !k) wcscpy(a->binding,L"output");
    if(command_surface() && !copy) {
        *a->text=0;
        if(k==0) wcscpy(a->binding,L"output");
    }
    wcscpy(a->event,L"-"); a->picked=0;
    *a->focus=*a->leave=*a->twice=*a->enter=*a->depart=*a->right=0; *a->holder=0; a->page=0; if(k==KT_TABS && !copy) a->turned=0;
    /* Mark suffixes in a single pass. Checking every candidate against
       every name made repeated drops of the same type cubic overall. */
    size_t prefix=wcslen(t->base);
    unsigned char *used=calloc((size_t)doc.count+2,1);
    if(used) for(int i=0;i<doc.count;i++) {
        PCWSTR id=doc.controls[i].name;
        if(wcsncmp(id,t->base,prefix) || id[prefix]<'1' || id[prefix]>'9') continue;
        wchar_t *end;
        unsigned long n=wcstoul(id+prefix,&end,10);
        if(!*end && n<=(unsigned long)doc.count) used[n]=1;
    }
    for (int n=1;;n++) {
        swprintf_s(a->name,64,L"%s%d",t->base,n);
        if (used ? !used[n] : !taken(a->name,-1)) break;
    }
    free(used);
    a->w=min(a->w,doc.width); a->h=min(a->h,doc.height);
    a->x=clamp(snap(x),0,doc.width-a->w); a->y=clamp(snap(y),0,doc.height-a->h);
    if(!copy && k==KT_LIST) wcscpy(a->columns,L"Name|Age:80");
    /* A status bar belongs to the bottom edge of the window. */
    if(!copy && k==KT_STATUS) { a->x=0; a->w=doc.width; a->y=doc.height-a->h; wcscpy(a->anchor,L"xb"); }
    a->lastX=a->x; a->lastY=a->y;
    doc.sel=doc.count++; join_page(doc.sel); changed();
}
static void erase(void) {
    if (!current()) return;
    if(options.confirmRemove && vc_message(frame,picks()>1?L"Remove the selected controls?":L"Remove the selected control?",L"Delete control",MB_YESNO)!=IDYES) return;
    remember();
    /* Mark first: removing a tab control would orphan what stands on it. */
    int n=0; for(int again=1;again;) { again=0; for(int i=0;i<doc.count;i++) if(!picked(i) && goes_along(i)) { doc.controls[i].picked=1; again=1; } }
    for(int i=0;i<doc.count;i++) if(!picked(i)) { Widget keep=doc.controls[i]; doc.controls[n++]=keep; }
    doc.count=n; doc.sel=-1; changed();
}
#include "text.inc"
/* The CRLF copy of each tab, as the project stores it. */
static void keep_source(int k,wchar_t *text) { if(!text) { out_of_memory(); return; } free(source[k]); source[k]=text; sourceStamp[k]++; }
static void set_source_text(int k,PCWSTR text) { keep_source(k,_wcsdup(text)); }
static void add_source(int k,PCWSTR more) {
    size_t n=wcslen(source[k]),m=wcslen(more); wchar_t *t=malloc((n+m+1)*sizeof *t);
    if(t) { wmemcpy(t,source[k],n); wmemcpy(t+n,more,m+1); }
    keep_source(k,t);
}
/* Text that was not touched since the last time is not copied again. */
static void capture_source(void) {
    if(!view) return;
    Code *c=codes+view-1; if(c->captured==c->version) return;
    keep_source(view-1,crlf_text(c)); c->captured=c->version; c->sourced=sourceStamp[view-1];
}
static void switch_view(int next) {
    if(hostFile>=0) { host_open(next); return; }
    set_view(next);
}
/* Every source tab owns a window, so its undo history, caret and place on
   screen survive a visit to another tab. Text is only compared after the
   project copy changed behind the back of the editor. */
static void sync_editor(int i) {
    Code *c=codes+i; loading++;
    if(editorStale[i]) SetWindowTextW(editors[i],source[i]);
    else if(c->captured!=c->version || c->sourced!=sourceStamp[i]) match_text(c,source[i]);
    editorStale[i]=0; c->captured=c->version; c->sourced=sourceStamp[i]; loading--;
}
/* Another document took over the buffers. Its editors start afresh. */
static void reset_editors(void) { textVersion++; if(app && app->source) forget_problems(); for(int i=0;i<3;i++) editorStale[i]=1; }
/* Capture the outgoing text before changing view, which also selects the
   destination buffer. */
static void set_view(int next) {
    if(!next && plain()) next=1; /* There is no form to show. */
    if (view==next && view) { SetFocus(app->source); return; }
    capture_source(); reset_editor(); view=next;
    if (completion) ShowWindow(completion,SW_HIDE);
    if (next) {
        HWND old=app->source;
        sync_editor(next-1);
        if(old!=editors[next-1]) { app->source=editors[next-1]; ShowWindow(old,SW_HIDE); }
        textVersion++; forget_problems(); highlight();
    }
    arrange();
    SetFocus(view?app->source:canvas);
    if(view) { nav_soon(); if(options.diagnostics) SetTimer(frame,47,250,NULL); }
    note(plain()?L"Ctrl+Space  Complete    |    F1  Help    |    F9  Breakpoint    |    F5  Start    |    F10  Step over":
        view==1?L"F7  Design    |    Ctrl+Space  Complete    |    F9  Breakpoint    |    F5  Start    |    F10  Step over":
        view==2?L"State header    •    Add per-form variables inside MainState":
        view==3?L"Project source file    •    #include \"ui.h\" for the ui_ functions":
        L"Drag a control onto the form    •    Double-click to edit its event    •    Alt bypasses snap");
}
void design_click(Main *m) { (void)m; switch_view(0); }
void code_click(Main *m) { (void)m; switch_view(1); }
void state_click(Main *m) { (void)m; switch_view(2); }

/* These modules share a single UI thread and translation unit. Project
   owns persistence, canvas owns design gestures, text and code own the source tabs.
   Shell and dock call those modules through the workspace message loop. */
#include "trace.inc"
#include "project.inc"
#include "tips.inc"
#include "canvas.inc"
#include "debug.inc"
#include "paint.inc"
#include "editor.inc"
int can_close(Main *);
void workspace_settings(int);
#include "layout.inc"
#include "shell.inc"
#include "update.inc"
#include "sheet.inc"
#include "problems.inc"
#include "safety.inc"
#include "checked.inc"
#include "lessons.inc"
#include "navigate.inc"
#include "dock.inc"
#include "areas.inc"
#include "workspace.inc"
#include "handlers.inc"

