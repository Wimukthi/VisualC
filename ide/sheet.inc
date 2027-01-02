/* The Properties window. Nine basic rows keep their own edit boxes. The
   rows from properties.def follow on one painted sheet, which borrows a
   single edit box for the value being typed. Both parts scroll as one. */
enum { CHECK, UNCHECK, CHOICE, NUMBER, COLOR, TEXTROW, FACE, EVENTROW, PICFILE };
#define ROW_CHECK CHECK
#define ROW_UNCHECK UNCHECK
#define ROW_CHOICE CHOICE
#define ROW_NUMBER NUMBER
#define ROW_COLOR COLOR
#define ROW_TEXT TEXTROW
#define ROW_FACE FACE
#define ROW_EVENT EVENTROW
#define ROW_FILE PICFILE
#define WIDE(s) VC_WIDEN(s)
typedef struct { PCWSTR label; int kind; size_t at; int argument,largest; PCWSTR controls,choices,help; unsigned long long mask; } SheetRow;
/* Limits come from the storage lines of the same file. */
enum {
#define PROP_NUMBER(key,field,largest) TOP_##field=largest,
#define PROP_TEXT(key,field,room) TOP_##field=room-1,
#define PROP_EVENT(key,field) TOP_##field=63,
#define FORM_NUMBER(key,field,largest) FORMTOP_##field=largest,
#define FORM_TEXT(key,field,room) FORMTOP_##field=room-1,
#define FORM_EVENT(key,field) FORMTOP_##field=63,
#include "../properties.def"
};
static SheetRow controlRows[]={
#define ROW(label,editor,field,argument,controls,choices,description) {WIDE(label),ROW_##editor,offsetof(Widget,field),argument,TOP_##field,WIDE(controls),WIDE(choices),WIDE(description),0},
#include "../properties.def"
};
static const SheetRow formRows[]={
#define FORM_ROW(label,editor,field,argument,choices,description) {WIDE(label),ROW_##editor,offsetof(Design,field),argument,FORMTOP_##field,NULL,WIDE(choices),WIDE(description),0},
#include "../properties.def"
};
static const struct { PCWSTR label,help; } basicHelp[]={
#define BASIC(label,description) {WIDE(label),WIDE(description)},
#include "../properties.def"
};
static const struct ControlHelp { PCWSTR type,caption,captionHelp,eventHelp,help; } controlHelp[]={
#define CONTROL(type,caption,captionHelp,eventHelp,description) {WIDE(#type),WIDE(caption),WIDE(captionHelp),WIDE(eventHelp),WIDE(description)},
#include "../properties.def"
};
static const struct ControlHelp *help_for(PCWSTR type) {
    for(size_t i=0;i<_countof(controlHelp);i++) if(!wcscmp(controlHelp[i].type,type)) return controlHelp+i;
    return controlHelp;
}
static void update_field(HWND,PCWSTR);
static void show_handler(PCWSTR);
static const Slot *propertyKey[]={&uiProperties_key0,&uiProperties_key1,&uiProperties_key2,&uiProperties_key3,&uiProperties_key4,&uiProperties_key5,&uiProperties_key6,&uiProperties_key7,&uiProperties_key8};
static const Slot *propertyValue[]={&uiProperties_value0,&uiProperties_value1,&uiProperties_value2,&uiProperties_value3,&uiProperties_value4,&uiProperties_value5,&uiProperties_value6,&uiProperties_value7,&uiProperties_value8};
static int worded(const SheetRow *r) { return r->kind>=TEXTROW; }
static HWND sheet,sheetEdit;
static const SheetRow *sheetRows[80];
static int nameAt=104,nameDrag,helpDrag,sheetCount,sheetAt=-1,sheetEditing=-1,propTop,sheetStep=26,thumbDrag=-1;
static int applies(const SheetRow *r,int kind) {
    return !r->mask || (r->mask>>kind&1);
}
static void prepare_rows(void) {
    for(size_t i=0;i<_countof(controlRows);i++) {
        SheetRow *r=controlRows+i; PCWSTR list=r->controls; int invert=*list=='~';
        if(*list=='*') continue;
        wchar_t words[500]; swprintf_s(words,500,L" %s ",list+invert);
        for(int k=0;k<NT;k++) {
            wchar_t word[40]; swprintf_s(word,40,L" %s ",tools[k].type);
            if((wcsstr(words,word)!=NULL)!=invert) r->mask|=1ull<<k;
        }
    }
}
/* Which rows apply to the selection. The IDE's own surfaces have none. */
static void collect_rows(void) {
    const SheetRow *active=sheetAt>=0 && sheetAt<sheetCount?sheetRows[sheetAt]:NULL;
    Widget *a=current();
    sheetCount=0;
    if(hostFile<0) {
        if(!a) for(size_t i=0;i<_countof(formRows);i++) sheetRows[sheetCount++]=formRows+i;
        else for(size_t i=0;i<_countof(controlRows);i++) if(applies(controlRows+i,type_of(a->kind))) sheetRows[sheetCount++]=controlRows+i;
    }
    sheetAt=-1;
    for(int i=0;i<sheetCount;i++) if(sheetRows[i]==active) sheetAt=i;
}
static char *row_value(const SheetRow *r) {
    Widget *a=current();
    return (a?(char *)a:(char *)&doc)+r->at;
}
static void row_text(const SheetRow *r,wchar_t *out,int n) {
    const char *at=row_value(r); int v=worded(r)?0:*(const int *)at;
    *out=0;
    switch(r->kind) {
    case CHECK: wcscpy_s(out,n,v&r->argument?L"Yes":L"No"); break;
    case UNCHECK: wcscpy_s(out,n,v&r->argument?L"No":L"Yes"); break;
    case NUMBER: if(v) swprintf_s(out,n,L"%d",v); break;
    case COLOR: if(v) swprintf_s(out,n,L"#%06X",v-1); break;
    case CHOICE: {
        PCWSTR p=r->choices;
        while(v-- && (p=wcschr(p,'|'))) p++;
        if(p) swprintf_s(out,n,L"%.*s",(int)wcscspn(p,L"|"),p);
        break;
    }
    default: wcscpy_s(out,n,(const wchar_t *)at);
    }
}
/* One edit for the whole selection. Each control takes the value only when
   the property applies to it. The Tab position belongs to a single control. */
static void set_row(const SheetRow *r,int number,PCWSTR text) {
    Widget *a=current();
    int words=worded(r),bit=r->kind==CHECK || r->kind==UNCHECK;
    remember();
    for(int i=a?0:-1;i<(a?doc.count:0);i++) {
        if(a && (!picked(i) || !applies(r,type_of(doc.controls[i].kind)) || (r->at==offsetof(Widget,tab) && i!=doc.sel))) continue;
        char *at=(a?(char *)(doc.controls+i):(char *)&doc)+r->at;
        if(words) wcscpy((wchar_t *)at,text);
        else if(bit) { if(number) *(int *)at|=r->argument; else *(int *)at&=~r->argument; }
        else *(int *)at=number;
    }
    changed();
}
static void describe_row(void) {
    wchar_t name[80]=L""; PCWSTR help=NULL; Widget *a=current();
    const struct ControlHelp *kind=a?help_for(a->kind):NULL;
    if(sheetAt>=0 && sheetAt<sheetCount) { wcscpy(name,sheetRows[sheetAt]->label); help=sheetRows[sheetAt]->help; }
    else if(selectedProp>=0 && selectedProp<PROPS) {
        GetWindowTextW(labels[selectedProp],name,80); help=basicHelp[selectedProp].help;
        if(kind && selectedProp==1) help=kind->captionHelp;
        if(!a && selectedProp==1) help=L"The words in the title bar of the window.";
        if(!a && (selectedProp==4 || selectedProp==5)) help=L"The size of the form without its border, in units of 1/96 inch.";
        if(kind && selectedProp==7) help=kind->eventHelp;
    } else if(kind) { wcscpy(name,a->kind); help=kind->help; }
    else { wcscpy(name,L"Form"); help=L"The window of your program. Drag controls onto it, and click one to see its properties here."; }
    if(hostFile>=0) return;
    wchar_t text[500]; swprintf_s(text,500,L"%s\r\n%s",name,help);
    update_field(hint,text);
}
/* The first rows are real fields. Lines make them part of the same list. */
static void rule_rows(HDC dc,int width,int rows) {
    int shown=clamp(PROPS-propTop,0,rows);
    for(int i=0;i<shown;i++) {
        int y=62+i*sheetStep;
        if(selectedProp==i+propTop) { box(dc,0,y,width-9,sheetStep,tile); box(dc,0,y,3,sheetStep,blue); }
        box(dc,0,y+sheetStep-1,width-9,1,blend(line,panel,55)); box(dc,nameAt,y,1,sheetStep,blend(line,panel,55));
    }
}
static int prop_color(HWND c,HDC dc,LRESULT *brush) {
    for(int i=0;i<PROPS;i++) if(c==prop[i] || c==labels[i]) {
        COLORREF under=selectedProp==i?tile:panel;
        SetTextColor(dc,c==labels[i] && selectedProp!=i?muted:IsWindowEnabled(c)?ink:muted); SetBkColor(dc,under); SetDCBrushColor(dc,under);
        *brush=(LRESULT)GetStockObject(DC_BRUSH); return 1;
    }
    return 0;
}
/* Rows in the whole list, rows on screen and the pixel layout. */
enum { NAME_WIDTH=104, HELP_HEIGHT=116, ROWS_TOP=62 };
static int help_height(int height) { return clamp(helpHeight?helpHeight:height<430?94:HELP_HEIGHT,30,max(30,height-ROWS_TOP-3*sheetStep)); }
static int list_rows(void) { return PROPS+sheetCount; }
static int page_rows(int height) { return max(3,(height-ROWS_TOP-help_height(height))/sheetStep); }
static void arrange_sheet(int width,int height) {
    sheetStep=height<500?23:27; nameAt=clamp(nameWidth?nameWidth:NAME_WIDTH,50,max(50,width-90));
    int page=page_rows(height);
    propTop=clamp(propTop,0,max(0,list_rows()-page));
    place(heading,uiProperties_heading.x,uiProperties_heading.y,width+uiProperties_heading.w-uiPropertiesWidth,uiProperties_heading.h,1);
    for(int i=0;i<PROPS;i++) {
        int y=ROWS_TOP+(i-propTop)*sheetStep,seen=i>=propTop && i<propTop+page;
        place(labels[i],propertyKey[i]->x,y,max(8,nameAt-4-propertyKey[i]->x),sheetStep-1,seen);
        int inset=i==7?1:(sheetStep-20)/2;
        place(prop[i],nameAt+(i==7?3:6),y+inset,width-nameAt-(i==7?22:25),sheetStep-2*inset-1,seen);
    }
    int above=clamp(PROPS-propTop,0,page),rest=min(page-above,sheetCount);
    place(sheet,0,ROWS_TOP+above*sheetStep,width-9,rest*sheetStep,rest>0);
    place(hint,uiProperties_hint.x,height-help_height(height)+6,width+uiProperties_hint.w-uiPropertiesWidth,max(1,help_height(height)-8),1);
    InvalidateRect(sheet,NULL,FALSE);
}
static void arrange_properties_now(void) {
    RECT r; GetClientRect(pane[PROPERTIES],&r);
    arrange_sheet(logical(r.right),logical(r.bottom));
    InvalidateRect(pane[PROPERTIES],NULL,FALSE);
}
static int sheet_first(void) { return max(0,propTop-PROPS); }
static void close_cell(int keep);
static void scroll_rows(int delta) {
    RECT r; GetClientRect(pane[PROPERTIES],&r);
    int next=clamp(propTop+delta,0,max(0,list_rows()-page_rows(logical(r.bottom))));
    if(next==propTop) return;
    if(selectedProp>=0) { int i=selectedProp; selectedProp=-1; commit(i); }
    close_cell(1); propTop=next; arrange_properties_now();
}
static void show_row(int i) {
    RECT r; GetClientRect(pane[PROPERTIES],&r);
    int page=page_rows(logical(r.bottom)),row=PROPS+i;
    if(row<propTop) scroll_rows(row-propTop); else if(row>=propTop+page) scroll_rows(row-propTop-page+1);
}
static void pick_row(int i) {
    sheetAt=clamp(i,-1,sheetCount-1);
    if(sheetAt>=0) show_row(sheetAt);
    describe_row(); InvalidateRect(sheet,NULL,FALSE);
}
static int accept_text(const SheetRow *r,wchar_t *s) {
    if(r->kind==EVENTROW) {
        if(*s && !usable_id(s)) { note(L"An event handler needs a lowercase C name, for example name_leave."); return 0; }
        set_row(r,0,s); return 1;
    }
    if(worded(r)) { set_row(r,0,s); return 1; }
    if(!*s) { set_row(r,0,NULL); return 1; }
    if(r->kind==COLOR) {
        unsigned v; wchar_t extra; PCWSTR p=s+(*s=='#');
        if(wcslen(p)!=6 || p[wcsspn(p,L"0123456789abcdefABCDEF")] || swscanf(p,L"%6x%lc",&v,&extra)!=1) { note(L"Enter a color such as #C02030, or click the square to choose one."); return 0; }
        set_row(r,(int)v+1,NULL); return 1;
    }
    int v=_wtoi(s);
    if(wcslen(s)>7 || s[wcsspn(s,L"0123456789")] || v>r->largest || v<r->argument) {
        wchar_t text[120]; swprintf_s(text,120,L"Enter a number from %d to %d, or leave it empty.",r->argument,r->largest);
        note(text); return 0;
    }
    set_row(r,v,NULL); return 1;
}
static void close_cell(int keep) {
    int i=sheetEditing; wchar_t s[200],old[200];
    if(i<0) return;
    sheetEditing=-1;
    GetWindowTextW(sheetEdit,s,200);
    int focused=GetFocus()==sheetEdit;
    ShowWindow(sheetEdit,SW_HIDE);
    if(focused) SetFocus(sheet);
    if(!keep || i>=sheetCount) return;
    row_text(sheetRows[i],old,200);
    wchar_t *p=s+wcsspn(s,L" \t"); size_t n=wcslen(p);
    while(n && (p[n-1]==' ' || p[n-1]=='\t')) p[--n]=0;
    if(wcscmp(p,old)) accept_text(sheetRows[i],p);
}
static void row_menu(int i) {
    const SheetRow *r=sheetRows[i]; wchar_t words[200],*ctx; PCWSTR names[16]; int n=0;
    wcscpy(words,r->choices);
    for(wchar_t *p=wcstok_s(words,L"|",&ctx);p && n<16;p=wcstok_s(NULL,L"|",&ctx)) names[n++]=p;
    int pick=choose(names,n,MOREPROPS,sheet,nameAt+2,(i-sheet_first()+1)*sheetStep);
    if(pick && pick-1!=*(int *)row_value(r)) set_row(r,pick-1,NULL);
}
static void pick_color(const SheetRow *r) {
    static COLORREF custom[16]; int v=max(0,*(int *)row_value(r)-1);
    CHOOSECOLORW d={sizeof d}; d.hwndOwner=frame; d.lpCustColors=custom; d.Flags=CC_RGBINIT|CC_FULLOPEN;
    d.rgbResult=RGB(v>>16&255,v>>8&255,v&255);
    if(ChooseColorW(&d)) set_row(r,(GetRValue(d.rgbResult)<<16|GetGValue(d.rgbResult)<<8|GetBValue(d.rgbResult))+1,NULL);
}
/* The font list fills the typeface, its size and its styles in one step. */
static void pick_font(const SheetRow *r) {
    LOGFONTW f={0}; Widget *a=current();
    int size=a?a->font:doc.font,style=a?a->style:0;
    lstrcpynW(f.lfFaceName,*(wchar_t *)row_value(r)?(PCWSTR)row_value(r):L"Segoe UI",32);
    f.lfHeight=-dip(size?size:16); f.lfWeight=style&S_BOLD?FW_BOLD:FW_NORMAL;
    f.lfItalic=!!(style&16); f.lfUnderline=!!(style&32); f.lfStrikeOut=!!(style&64); f.lfCharSet=DEFAULT_CHARSET;
    CHOOSEFONTW d={sizeof d}; d.hwndOwner=frame; d.lpLogFont=&f; d.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT|CF_FORCEFONTEXIST|CF_NOVERTFONTS|CF_NOSCRIPTSEL|(a?CF_EFFECTS:0);
    if(!ChooseFontW(&d)) return;
    size=clamp(logical(abs(f.lfHeight)),6,a?200:72);
    remember();
    if(!a) { wcscpy(doc.face,f.lfFaceName); doc.font=size; }
    else for(int i=0;i<doc.count;i++) if(picked(i) && applies(r,type_of(doc.controls[i].kind))) {
        Widget *b=doc.controls+i;
        wcscpy(b->face,f.lfFaceName); b->font=size;
        b->style=(b->style&~(S_BOLD|16|32|64))|(f.lfWeight>=600?S_BOLD:0)|(f.lfItalic?16:0)|(f.lfUnderline?32:0)|(f.lfStrikeOut?64:0);
    }
    changed();
}
static void pick_file(const SheetRow *r) {
    wchar_t name[200]; if(pick_picture(name,min(200,r->largest+1),!current())) set_row(r,0,name);
}
static void row_handler(const SheetRow *r) {
    wchar_t fn[80]; Widget *a=current();
    wcscpy(fn,(PCWSTR)row_value(r));
    if(!*fn) {
        /* "On focus" of text1 becomes text1_focus. */
        swprintf_s(fn,80,L"%s_%s",a?a->name:L"form",r->label+3); _wcslwr_s(fn,80);
        if(wcslen(fn)>63) { note(L"Shorten the control name first"); return; }
        set_row(r,0,fn);
    }
    capture_source();
    show_handler(fn);
}
static void open_cell(int i,int letter) {
    const SheetRow *r=sheetRows[i]; wchar_t s[200];
    close_cell(1);
    if(i>=sheetCount) return;
    if(r->kind==CHECK || r->kind==UNCHECK) { set_row(r,!(*(int *)row_value(r)&r->argument),NULL); return; }
    if(r->kind==CHOICE) { row_menu(i); return; }
    row_text(r,s,200);
    RECT area; GetClientRect(sheet,&area);
    int button=r->kind>=FACE?26:0,swatch=r->kind==COLOR?26:0;
    SendMessageW(sheetEdit,EM_SETLIMITTEXT,worded(r)?r->largest:7,0);
    SetWindowTextW(sheetEdit,s); sheetEditing=i;
    place(sheetEdit,nameAt+2+swatch,(i-sheet_first())*sheetStep+3,logical(area.right)-nameAt-4-button-swatch,sheetStep-5,1);
    SetFocus(sheetEdit); SendMessageW(sheetEdit,EM_SETSEL,0,-1);
    if(letter) SendMessageW(sheetEdit,WM_CHAR,letter,0);
}
/* Keys while the sheet or its edit box has the focus. Nothing may reach
   the form designer, where Delete removes the selected control. */
static int sheet_key(HWND w,int key) {
    int ctrl=GetKeyState(VK_CONTROL)<0;
    if(!sheet || (w!=sheet && w!=sheetEdit)) return 0;
    if(key==VK_F5 || key==VK_F7 || key==VK_F1 || (ctrl && (key=='S' || key==VK_F4))) { close_cell(1); return 0; }
    if(w==sheetEdit) {
        if(key==VK_RETURN) { close_cell(1); return 1; }
        if(key==VK_ESCAPE) { close_cell(0); return 1; }
        if(key==VK_UP || key==VK_DOWN) { int i=sheetEditing; close_cell(1); pick_row(clamp(i+(key==VK_DOWN?1:-1),0,sheetCount-1)); return 1; }
        if(ctrl && key=='A') { SendMessageW(w,EM_SETSEL,0,-1); return 1; }
        return -1;
    }
    if(ctrl && (key=='Z' || key=='Y')) { if(key=='Z') undo_click(app); else redo_click(app); return 1; }
    if(key==VK_ESCAPE) { SetFocus(canvas); return 1; }
    if(key==VK_UP && sheetAt<=0) { sheetAt=-1; scroll_rows(-PROPS); SetFocus(prop[PROPS-1]); return 1; }
    if(key==VK_UP || key==VK_DOWN) { pick_row(sheetAt+(key==VK_DOWN?1:-1)); return 1; }
    if(key==VK_HOME || key==VK_END) { pick_row(key==VK_HOME?0:sheetCount-1); return 1; }
    if(key==VK_PRIOR || key==VK_NEXT) { pick_row(clamp(sheetAt+(key==VK_NEXT?6:-6),0,sheetCount-1)); return 1; }
    if((key==VK_RETURN || key==VK_F2 || key==VK_SPACE) && sheetAt>=0) { open_cell(sheetAt,0); return 1; }
    return -1;
}
/* The line between names and values can be dragged in both parts. */
static void drag_names(int x) { nameWidth=max(50,x); close_cell(1); arrange_properties_now(); UpdateWindow(pane[PROPERTIES]); UpdateWindow(sheet); }
static int on_names(int x) { return abs(x-nameAt)<5; }
static void row_popup(int i,int x,int y);
static LRESULT CALLBACK sheet_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    RECT area; GetClientRect(w,&area);
    int width=logical(area.right),height=logical(area.bottom),x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_GETDLGCODE: return DLGC_WANTARROWS|DLGC_WANTCHARS;
    case WM_CTLCOLOREDIT: return SendMessageW(frame,msg,wp,lp);
    case WM_SETFOCUS: if(sheetAt<0 && sheetCount && !(GetKeyState(VK_LBUTTON)<0)) pick_row(sheet_first()); /* fall through */
    case WM_KILLFOCUS: InvalidateRect(w,NULL,FALSE); return 0;
    case WM_COMMAND:
        if((HWND)lp==sheetEdit && HIWORD(wp)==EN_KILLFOCUS) close_cell(1);
        return 0;
    case WM_CHAR:
        if(wp>32 && sheetAt>=0 && sheetAt<sheetCount && sheetRows[sheetAt]->kind>=NUMBER) open_cell(sheetAt,(int)wp);
        return 0;
    case WM_SETCURSOR: {
        POINT p; GetCursorPos(&p); ScreenToClient(w,&p);
        if((HWND)wp!=w || !on_names(logical(p.x))) break;
        SetCursor(LoadCursorW(NULL,IDC_SIZEWE)); return TRUE;
    }
    case WM_RBUTTONUP: {
        int i=sheet_first()+y/sheetStep; if(i>=sheetCount) return 0;
        SetFocus(w); close_cell(1); pick_row(i); row_popup(i,x,y); return 0;
    }
    case WM_LBUTTONUP: if(nameDrag) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: nameDrag=0; return 0;
    case WM_LBUTTONDBLCLK: case WM_LBUTTONDOWN: {
        if(on_names(x)) { if(msg==WM_LBUTTONDBLCLK) { nameWidth=0; arrange_properties_now(); } else { nameDrag=1; SetCapture(w); } return 0; }
        int i=sheet_first()+y/sheetStep;
        if(selectedProp>=0 || GetFocus()!=w) SetFocus(w);
        if(i>=sheetCount) return 0;
        int edge=width-26; const SheetRow *r=sheetRows[i];
        close_cell(1); pick_row(i);
        if(i>=sheetCount || sheetRows[i]!=r || (x<nameAt && msg==WM_LBUTTONDOWN)) return 0;
        if(r->kind==COLOR && x<nameAt+28) pick_color(r);
        else if(r->kind==FACE && x>=edge) pick_font(r);
        else if(r->kind==PICFILE && x>=edge) pick_file(r);
        else if(r->kind==EVENTROW && (x>=edge || msg==WM_LBUTTONDBLCLK)) row_handler(r);
        else if(msg==WM_LBUTTONDOWN || r->kind<NUMBER) open_cell(i,0);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if(nameDrag) { drag_names(x); return 0; }
        int i=sheet_first()+y/sheetStep;
        if(i<sheetCount) hover_tip(w,sheetRows[i]->help,2000+i);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps);
        HDC dc=begin_buffer(&sheetBuffer,target,ps.rcPaint);
        SetBkMode(dc,TRANSPARENT); box(dc,0,0,width,height,panel);
        int focused=GetFocus()==w || GetFocus()==sheetEdit;
        for(int i=sheet_first(),top=0;i<sheetCount && top<height;i++,top+=sheetStep) {
            const SheetRow *r=sheetRows[i]; wchar_t s[200]; row_text(r,s,200);
            int set=r->kind==CHECK || r->kind==UNCHECK?(*(int *)row_value(r)&r->argument)!=0:r->kind==CHOICE?*(int *)row_value(r)!=0:*s!=0,left=nameAt+7;
            if(i==sheetAt) { box(dc,0,top,width,sheetStep,tile); box(dc,0,top,3,sheetStep,focused?blue:muted); }
            box(dc,0,top+sheetStep-1,width,1,blend(line,panel,55)); box(dc,nameAt,top,1,sheetStep,blend(line,panel,55));
            label(dc,8,top,nameAt-8,sheetStep,r->label,i==sheetAt?ink:muted,0);
            if(r->kind==COLOR) {
                int v=*(int *)row_value(r);
                box(dc,nameAt+6,top+(sheetStep-15)/2,16,15,v?RGB((v-1)>>16&255,(v-1)>>8&255,(v-1)&255):panel);
                outline(dc,nameAt+6,top+(sheetStep-15)/2,16,15,muted); left=nameAt+29;
                if(!v) wcscpy(s,L"Theme");
            }
            int edge=r->kind==CHOICE || r->kind>=FACE?26:0;
            /* Values that differ from the start setting stand out. */
            label(dc,left,top,width-left-edge,sheetStep,s,set?blue:ink,set?2:0);
            if(edge) label(dc,width-26,top,24,sheetStep,r->kind==CHOICE?L"▾":r->kind==EVENTROW?L"→":L"…",muted,1);
        }
        present_buffer(&sheetBuffer,dc,target,ps.rcPaint);
        EndPaint(w,&ps); return 0;
    }
    }
    return DefWindowProcW(w,msg,wp,lp);
}
static void create_sheet(void) {
    WNDCLASSW cls={0};
    cls.style=CS_DBLCLKS; cls.lpfnWndProc=sheet_proc; cls.hInstance=GetModuleHandleW(NULL);
    cls.hCursor=LoadCursorW(NULL,IDC_ARROW); cls.lpszClassName=L"VCPropertySheet";
    RegisterClassW(&cls);
    sheet=CreateWindowExW(0,cls.lpszClassName,L"More properties",WS_CHILD|WS_CLIPCHILDREN|WS_TABSTOP,0,0,1,1,pane[PROPERTIES],(HMENU)560,cls.hInstance,NULL);
    sheetEdit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|ES_AUTOHSCROLL,0,0,1,1,sheet,(HMENU)561,cls.hInstance,NULL);
    prepare_rows();
}
/* A slim scroll bar on the right edge of the window. */
static int thumb_rect(int width,int height,RECT *r) {
    int page=page_rows(height),all=list_rows(),track=page*sheetStep;
    if(all<=page) return 0;
    int size=max(24,track*page/all),top=ROWS_TOP+MulDiv(propTop,track-size,all-page);
    *r=(RECT){width-7,top,width-2,top+size}; return 1;
}
static void drag_thumb(int y,int height) {
    int page=page_rows(height),all=list_rows(),track=page*sheetStep,size=max(24,track*page/all);
    scroll_rows(MulDiv(y-thumbDrag-ROWS_TOP,all-page,max(1,track-size))-propTop);
}
