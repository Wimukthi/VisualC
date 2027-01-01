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
#include "Main.ui.h"
#include "build.h"
#include "version.h"

enum { MAX_ITEMS=128, DEPTH=40, CAP=262144, PROPS=9 };
typedef struct {
    wchar_t kind[16], name[64], text[220], anchor[8], event[64];
    int x,y,w,h;
    wchar_t binding[112];
} Widget;
typedef struct {
    int width,height,count,sel,startX,startY;
    wchar_t title[64];
    Widget controls[MAX_ITEMS];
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
    {L"ActiveX",L"activex",L"",L"event",192,80}
};
#define NT ((int)_countof(tools))
static Main *app;
static HWND labels[PROPS],heading,hint;
enum { TOOLS, PROJECT, PROPERTIES, LAYOUT, PANELS };
static HWND frame,canvas,prop[PROPS],output,header,pane[PANELS];
static int floating[PANELS],hidden[PANELS],fullWidth,toolbar=1,zoomMode=100;
void set_theme(Main *,int);
void theme_window(HWND);
typedef struct { DWORD theme,completion,diagnostics,syntax,spaces,updates,autoOutput,gridSize,editorSize,confirmRemove,remember; } Options;
static Options options={0,1,1,1,4,1,1,8,16,0,1};
static void preferences(int save) {
    DWORD size=sizeof options;
    if(save) RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\VisualC",L"Preferences1",REG_BINARY,&options,size);
    else {
        Options o={0};
        if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\VisualC",L"Preferences1",RRF_RT_REG_BINARY,NULL,&o,&size)==ERROR_SUCCESS &&
          size==sizeof o && o.theme<3 && o.spaces>=1 && o.spaces<=8 && o.gridSize>=2 && o.gridSize<=32 && o.editorSize>=10 && o.editorSize<=32) options=o;
    }
}
void theme_click(Main *m) { options.theme=(options.theme+1)%3; preferences(1); set_theme(m,(int)options.theme); }
static int vc_message(HWND,PCWSTR,PCWSTR,UINT);
static void check_updates(int manual);
static void popup(int index,int x,int y);
static void command(int cmd);
static void place(HWND,int,int,int,int,int);
static COLORREF blend(COLORREF,COLORREF,int);
static void commit(int);
static void metrics(void);
static Design doc,*undo[DEPTH],*redo[DEPTH],before;
static int nu,nr,dirty,view,loading,drag,tool=-1,hot=-1,grid=8,selectedProp=-1;
static int projectFold;
static int outlineStart,menuHot=-1,barHot=-1,fullHeight,cw,ch,ox,oy,sx,sy,mx,my,zoom=100;
static HFONT ui,bold;
static COLORREF ink,panel,back,tile,blue,muted,line;
static UINT scale;
static wchar_t source[2][CAP],path[MAX_PATH],jobdir[128];
enum { FORM_LIMIT=12 };
typedef struct { Design layout; wchar_t code[2][CAP]; } Document;
static Document *pages;
static int active,forms=1,first=1,buildCount,buildFirst,debugBuild;
static void highlight(void);
static void paint_gutter(HDC);
static void click_gutter(int,int);
static void reveal_code(void);
static int breakpoint_row(void);
static void reset_editor(void);
static void reference_reset(void);
static void clear_breakpoints(void);
static int debugging(void);
static void launch_debug(void);
static HWND completion;
static HANDLE job,child;
static int buildKind,showlog;
static void sync_props(void);
static void arrange(void);
static int hostFile=-1;
static void host_open(int);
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
static void redraw(void) { if (canvas) InvalidateRect(canvas,NULL,FALSE);
    if (header) InvalidateRect(header,NULL,FALSE);
    for(int i=0;i<PANELS;i++) if(pane[i]) InvalidateRect(pane[i],NULL,FALSE); }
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
static int taken(PCWSTR s,int skip) {
    for (int i=0;i<doc.count;i++) if (i!=skip && !wcscmp(doc.controls[i].name,s)) return 1;
    return 0;
}
static size_t design_bytes(const Design *d) {
    return offsetof(Design,controls)+sizeof(Widget)*d->count;
}
static void clear_stack(Design **stack,int *n) {
    while (*n) free(stack[--*n]);
}
static void push(Design **stack,int *n,const Design *value) {
    size_t bytes=design_bytes(value);
    Design *entry=malloc(bytes);
    if (!entry) return;
    memcpy(entry,value,bytes);
    if (*n==DEPTH) {
        free(stack[0]); memmove(stack,stack+1,(DEPTH-1)*sizeof *stack); (*n)--;
    }
    stack[(*n)++]=entry;
}
static void pop(Design **stack,int *n) {
    Design *entry=stack[--*n];
    memcpy(&doc,entry,design_bytes(entry)); free(entry);
}
static void remember(void) { push(undo,&nu,&doc); clear_stack(redo,&nr); }
static void title(void) {
    redraw();
    wchar_t buf[400];
    swprintf_s(buf,400,L"%s%s   —   VisualC",dirty?L"* ":L"",*path?wcsrchr(path,L'\\')+1:doc.title);
    SetWindowTextW(frame,buf);
}
static void changed(void) { dirty=1; title(); sync_props(); redraw(); }
static void select_item(int i) { doc.sel=i; sync_props(); redraw(); }
void undo_click(Main *m) {
    if (view) { SendMessageW(m->source,WM_UNDO,0,0); return; }
    if (nu) { push(redo,&nr,&doc); pop(undo,&nu); changed(); }
}
void redo_click(Main *m) {
    if (view) { SendMessageW(m->source,EM_REDO,0,0); return; }
    if (nr) { push(undo,&nu,&doc); pop(redo,&nr); changed(); }
}
static void add(int k,int x,int y,const Widget *copy) {
    if (doc.count>=MAX_ITEMS) { note(L"Form limit reached"); return; }
    remember();
    const struct Tool *t=&tools[k];
    Widget *a=&doc.controls[doc.count];
    *a=(Widget){0};
    if (copy) *a=*copy;
    else {
        wcscpy(a->kind,t->type); wcscpy(a->text,t->caption);
        wcscpy(a->anchor,L"-"); a->w=t->w; a->h=t->h;
    }
    wcscpy(a->event,L"-");
    for (int n=1;;n++) {
        swprintf_s(a->name,64,L"%s%d",t->base,n);
        if (!taken(a->name,-1)) break;
    }
    a->w=min(a->w,doc.width); a->h=min(a->h,doc.height);
    a->x=clamp(snap(x),0,doc.width-a->w); a->y=clamp(snap(y),0,doc.height-a->h);
    doc.sel=doc.count++; changed();
}
static void erase(void) {
    if (!current()) return;
    if(options.confirmRemove && vc_message(frame,L"Remove the selected control?",L"Delete control",MB_YESNO)!=IDYES) return;
    remember();
    memmove(current(),current()+1,(doc.count-doc.sel-1)*sizeof(Widget));
    doc.count--; doc.sel=-1; changed();
}
static void capture_source(void) {
    if (view) {
        GETTEXTEX g={sizeof source[0],GT_USECRLF,1200,NULL,NULL};
        SendMessageW(app->source,EM_GETTEXTEX,(WPARAM)&g,(LPARAM)source[view-1]);
    }
}
static void switch_view(int next) {
    if(hostFile>=0) { host_open(next); return; }
    set_view(next);
}
static void set_view(int next) {
    if (view==next && view) { SetFocus(app->source); return; }
    capture_source(); reset_editor(); view=next;
    if (completion) ShowWindow(completion,SW_HIDE);
    if (next) {
        loading++;
        SetWindowTextW(app->source,source[next-1]);
        loading--; highlight();
    }
    arrange();
    SetFocus(view?app->source:canvas);
    note(view==1?L"F7  Design    |    Ctrl+Space  Complete    |    F9  Breakpoint    |    F5  Start    |    F10  Step over":
        view==2?L"State header    •    Add per-form variables inside MainState":
        L"Drag a control onto the form    •    Double-click to edit its event    •    Alt bypasses snap");
}
void design_click(Main *m) { (void)m; switch_view(0); }
void code_click(Main *m) { (void)m; switch_view(1); }
void state_click(Main *m) { (void)m; switch_view(2); }

#include "project.inc"
#include "canvas.inc"
#include "debug.inc"
#include "editor.inc"
#include "paint.inc"
int can_close(Main *);
void workspace_settings(int);
#include "shell.inc"
#include "update.inc"
#include "dock.inc"
#include "workspace.inc"

