/* Slot pointers remain valid for the process lifetime. The floating
   and docked views share the same HWND, title and designer width. */
static int startDrag=-1,layoutDrag;
static POINT origin;
static int dockWidth(int i) { return panelSlot[i]->w; }
static int dockHeight(int i) { return i>=FIRST_PANE?panelSlot[i]->h+28:i==TOOLS?610:i==PROJECT?190:i==PROPERTIES?422:218; }
static void dock_panel(int id,int detach) {
    HWND w=pane[id];
    if (floating[id]==detach) return;
    ShowWindow(w,SW_HIDE);
    floating[id]=detach; raise_panel(id);
    if (detach) {
        SetParent(w,NULL);
        SetWindowLongPtrW(w,GWL_STYLE,WS_POPUP|WS_CLIPCHILDREN|WS_THICKFRAME);
        SetWindowLongPtrW(w,GWLP_HWNDPARENT,(LONG_PTR)frame);
        POINT p; GetCursorPos(&p);
        SetWindowPos(w,HWND_TOP,p.x-dip(64),p.y-dip(14),dip(dockWidth(id)+14),dip(dockHeight(id)+14),
            SWP_FRAMECHANGED|SWP_NOACTIVATE);
    } else {
        SetWindowLongPtrW(w,GWLP_HWNDPARENT,0);
        SetWindowLongPtrW(w,GWL_STYLE,WS_CHILD|WS_CLIPCHILDREN);
        SetParent(w,frame);
        SetWindowPos(w,NULL,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    }
    if(detach) theme_window(w);
    arrange();
}
static int toolTop;
_Static_assert(_countof(toolRows)==NT,"Every toolbox control needs one designer row");
/* A row number is a display position. Only translate it to a tool kind
   after checking the scroll range, including on drag-capture messages. */
static int tool_row(int kind) {
    for(int i=0;i<NT;i++) if(toolRows[i].kind==kind) return i;
    return -1;
}
static void dock_label(HDC dc,const Slot *a,int dx,COLORREF color,int style) {
    label(dc,a->x+dx,a->y,a->w,a->h,a->text,color,style);
}
static int rows_for(int height) { return toolShare?clamp(toolShare,3,max(3,min(NT,(height-150)/29))):clamp((height-180)/29,8,NT); }
/* The files of the project. Forms hold three files each and open like
   folders. A project with one form shows them without the folder. */
enum { ROW_FORM, TREE_FILE, ROW_EXTRA };
typedef struct { int kind,page,part; } TreeRow;
static TreeRow *tree;
static int treeTop;
static int form_open(int i) { return pages[i].fold?pages[i].fold>0:i==active; }
static int tree_rows(void) {
    static int room; int n=0,need=forms*4+extraCount+1;
    if(projectFold || closed) return 0;
    if(need>room) { TreeRow *more=realloc(tree,(size_t)need*2*sizeof *tree); if(!more) return 0; tree=more; room=need*2; }
    for(int i=0;i<forms;i++) {
        if(forms>1) tree[n++]=(TreeRow){ROW_FORM,i,0};
        if(forms==1 || form_open(i)) for(int part=plain();part<3;part++) tree[n++]=(TreeRow){TREE_FILE,i,part};
    }
    for(int i=0;i<extraCount;i++) tree[n++]=(TreeRow){ROW_EXTRA,i,0};
    return n;
}
static int row_shown(const TreeRow *r) {
    return r->kind==ROW_EXTRA?view==3 && extraActive==r->page:r->page==active && (r->kind==TREE_FILE?view<3 && r->part==view:!form_open(active) && view<3);
}
/* Lists longer than their panel. Each has a bar that can be dragged. */
typedef struct { int all,page,top,track,*at; } List;
static int listDrag,listGrab,toolDrag;
static int list_of(int id,int which,int height,List *l) {
    int split=60+rows_for(height)*29;
    if(id==PROJECT && which==1) { int top=uiExplorer_files.y,page=max(1,(height-top)/26); *l=(List){hostFile>=0?HOST_COUNT:tree_rows(),page,top,page*26,hostFile>=0?&hostTop:&treeTop}; }
    else if(id==TOOLS && which==1) *l=(List){NT,rows_for(height),60,split-60,&toolTop};
    else if(id==TOOLS && which==2 && height>=380) { int page=max(1,(height-split-31)/26); *l=(List){doc.count+1,page,split+31,page*26,&outlineStart}; }
    else return 0;
    *l->at=clamp(*l->at,0,max(0,l->all-l->page));
    return l->all>l->page;
}
static int list_thumb(const List *l,int *size) {
    *size=clamp(l->track*l->page/l->all,20,l->track);
    return l->top+MulDiv(*l->at,l->track-*size,l->all-l->page);
}
static void draw_bars(HDC dc,int id,int width,int height) {
    List l; int size;
    for(int i=1;i<3;i++) if(list_of(id,i,height,&l)) { int y=list_thumb(&l,&size); box(dc,width-7,y,5,size,listDrag==i && GetCapture()==pane[id]?blue:muted); }
}
static void drag_list(int id,int y,int height) {
    List l; int size; if(!list_of(id,listDrag,height,&l)) return;
    list_thumb(&l,&size); *l.at=clamp(MulDiv(y-listGrab-l.top,l.all-l.page,max(1,l.track-size)),0,l.all-l.page);
    InvalidateRect(pane[id],NULL,FALSE);
}
static int grab_list(int id,int x,int y,int width,int height) {
    List l; int size;
    if(x>=width-10) for(int i=1;i<3;i++) if(list_of(id,i,height,&l) && y>=l.top && y<l.top+l.track) {
        int at=list_thumb(&l,&size); listDrag=i; listGrab=y>=at && y<at+size?y-at:size/2;
        SetCapture(pane[id]); drag_list(id,y,height); return 1;
    }
    return 0;
}
static void form_picker(HWND w) {
    HMENU list=CreatePopupMenu();
    Action *choices=calloc((size_t)forms+1,sizeof *choices);
    wchar_t (*captions)[128]=calloc(forms,sizeof *captions);
    if(!choices || !captions) { free(choices); free(captions); DestroyMenu(list); return; }
    HBRUSH menuBrush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,menuBrush}; SetMenuInfo(list,&info);
    for (int i=0;i<forms;i++) {
        swprintf_s(captions[i],128,L"%sForm%d    %s%s",i==active?L"•  ":L"",i+1,i==active?doc.title:pages[i].layout.title,i+1==first?L"   ★":L"");
        choices[i]=(Action){OPEN,captions[i],NULL};
        AppendMenuW(list,MF_OWNERDRAW,i+1,(PCWSTR)&choices[i]);
    }
    AppendMenuW(list,MF_SEPARATOR|MF_OWNERDRAW,0,NULL);
    choices[forms]=(Action){NEW,L"Add Form…",NULL};
    AppendMenuW(list,MF_OWNERDRAW,forms+1,(PCWSTR)&choices[forms]);
    POINT p={dip(30),dip(uiExplorer_files.y)}; ClientToScreen(w,&p);
    int pick=track_menu(list,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y);
    DestroyMenu(list); DeleteObject(menuBrush);
    free(choices); free(captions);
    if (pick==forms+1) command(ADDFORM); else if (pick) goto_page(pick-1,0);
}
/* The short docked explorer may show only three rows. Its header opens
   every form in one click without scrolling past implementation files. */
static void surface_picker(HWND w) {
    HMENU menu=CreatePopupMenu();
    Action *items=calloc(hostCount,sizeof *items);
    if(!items) { DestroyMenu(menu); return; }
    HBRUSH brush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush};
    SetMenuInfo(menu,&info);
    append_creators(menu);
    for(int i=BASE_FILES;i<designEnd;i++) {
        int k=additions[i-BASE_FILES].kind;
        items[i]=(Action){k==EXT_PANE?PANE0+2:k==EXT_MENU?DESIGN:k==EXT_BAR?TOOLBAR:RUN,host_caption(i),NULL};
        AppendMenuW(menu,MF_OWNERDRAW,i+1,(PCWSTR)&items[i]);
    }
    if(designEnd>BASE_FILES) AppendMenuW(menu,MF_SEPARATOR|MF_OWNERDRAW,0,NULL);
    for(int i=0;i<formsEnd;i++) if(host_visual(i) && (i<BASE_FILES || i>=designEnd)) {
        items[i]=(Action){DESIGN,host_files[i]+4,NULL};
        AppendMenuW(menu,MF_OWNERDRAW,i+1,(PCWSTR)&items[i]);
    }
    POINT p={0,dip(uiExplorer_files.y)}; ClientToScreen(w,&p);
    int pick=track_menu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y);
    DestroyMenu(menu); DeleteObject(brush);
    free(items);
    if(pick>CREATE_BASE) command(pick-CREATE_BASE);
    else if(pick) host_open(pick-1);
}
static void project_draw(HDC dc,int width,int height) {
    if(hostFile>=0) {
        int rows=max(1,(height-uiExplorer_files.y)/26);
        hostTop=clamp(hostTop,0,max(0,HOST_COUNT-rows));
        flat(dc,8,28,26,28,PANE0+1,1);
        label(dc,40,uiExplorer_picker.y,width-68,uiExplorer_picker.h,uiExplorer_picker.text,ink,2);
        label(dc,width-26,uiExplorer_picker.y,22,uiExplorer_picker.h,L"▾",blue,1);
        for(int j=0;j<rows && j+hostTop<HOST_COUNT;j++) {
            int i=j+hostTop,y=uiExplorer_files.y+26*j;
            if(i==hostFile) { box(dc,3,y,width-6,26,tile); box(dc,3,y,3,26,blue); }
            flat(dc,12,y,28,26,host_visual(i)?DESIGN:CODE,1);
            label(dc,46,y,width-50,26,host_caption(i),i==hostFile?blue:ink,0);
        }
        return;
    }
    if(closed) { label(dc,14,30,width-28,26,L"No project is open",muted,0); return; }
    label(dc,10,28,20,28,projectFold?L"▸":L"▾",ink,1);
    flat(dc,30,28,23,28,PANE0+1,1);
    wchar_t caption[100]; if(plain() || forms>1) wcscpy_s(caption,100,settings.name); else swprintf_s(caption,100,L"★ 1  %s",doc.title);
    label(dc,54,28,width-(plain()?60:145),28,caption,ink,2);
    if(!plain()) {
    dock_label(dc,&uiExplorer_previous,width-uiExplorerWidth,blue,3);
    dock_label(dc,&uiExplorer_next,width-uiExplorerWidth,blue,3);
    dock_label(dc,&uiExplorer_create,width-uiExplorerWidth,blue,3);
    }
    int all=tree_rows(),rows=max(1,(height-uiExplorer_files.y)/26);
    /* Bring the file that was just opened into view. */
    static int shown=-1; int now=view==3?-2-extraActive:active*4+view;
    if(now!=shown) { shown=now; for(int i=0;i<all;i++) if(row_shown(tree+i)) treeTop=i<treeTop?i:i>=treeTop+rows?i-rows+1:treeTop; }
    treeTop=clamp(treeTop,0,max(0,all-rows));
    for(int j=treeTop;j<all && j<treeTop+rows;j++) {
        const TreeRow *r=tree+j; int y=uiExplorer_files.y+(j-treeTop)*26,x=forms>1 && r->kind==TREE_FILE?60:forms>1?30:42; wchar_t name[140];
        if(row_shown(r)) { box(dc,4,y,width-8,26,tile); box(dc,4,y,3,26,blue); }
        if(r->kind==ROW_FORM) { label(dc,12,y,18,26,form_open(r->page)?L"▾":L"▸",ink,1); swprintf_s(name,140,L"%s%d  %s",first==r->page+1?L"★ ":L"",r->page+1,r->page==active?doc.title:pages[r->page].layout.title); }
        else if(r->kind==ROW_EXTRA) wcscpy_s(name,140,extras[r->page].name);
        else if(r->part) page_file(name,32,settings.kind,r->page,r->part);
        else swprintf_s(name,140,L"Form%d.form",r->page+1);
        flat(dc,x,y,28,26,r->kind==ROW_FORM?FORM:r->kind==ROW_EXTRA || r->part?CODE:DESIGN,1);
        label(dc,x+32,y,width-x-44,26,name,ink,r->kind==ROW_FORM && r->page==active?2:0);
    }
}
static void toolbox_draw(HDC dc,int width,int height) {
    int shown=rows_for(height),split=60+shown*29;
    dock_label(dc,&uiToolbox_controls,0,muted,2);
    dock_label(dc,&uiToolbox_up,width-uiToolboxWidth,blue,1);
    dock_label(dc,&uiToolbox_down,width-uiToolboxWidth,blue,1);
    toolTop=clamp(toolTop,0,NT-shown);
    for (int i=toolTop;i<toolTop+shown;i++) {
        int y=60+(i-toolTop)*29;
        int kind=toolRows[i].kind;
        const Slot *row=toolRows[i].slot;
        int rw=row->w+width-uiToolboxWidth;
        if(kind==hot || kind==tool) box(dc,row->x,y,rw,row->h,tile);
        if(kind==tool) box(dc,row->x,y,3,row->h,blue);
        flat(dc,row->x+5,y,32,row->h,INSERT0+kind,1);
        label(dc,row->x+44,y,rw-44,row->h,row->text,ink,0);
    }
    if (height<380) return;
    box(dc,0,split,width,28,tile);
    label(dc,uiToolbox_outline.x,split,width-16,uiToolbox_outline.h,uiToolbox_outline.text,ink,2);
    int rows=max(1,(height-split-31)/26);
    outlineStart=clamp(outlineStart,0,max(0,doc.count+1-rows));
    for (int j=0;j<rows && j+outlineStart<=doc.count;j++) {
        int i=j+outlineStart-1,y=split+31+j*26;
        if (doc.sel==i) box(dc,4,y,width-8,26,tile);
        if (i<0) label(dc,12,y,width-24,26,L"▾   Main",blue,2);
        else {
            Widget *a=&doc.controls[i];
            flat(dc,20,y,26,26,INSERT0+type_of(a->kind),1);
            label(dc,48,y,width-54,26,a->name,i==doc.sel?blue:ink,0);
        }
    }
}
static RECT monitor_rect(int width,int height) {
    const Slot *a=&uiFormLayout_monitor;
    int available=width+a->w-uiFormLayoutWidth;
    int mw=max(8,min(available,(height+a->h-uiFormLayoutHeight)*16/9)),mh=mw*9/16;
    int x=a->x+(available-mw)/2;
    return (RECT){x,a->y,x+mw,a->y+mh};
}
static void layout_draw(HDC dc,int width,int height) {
    if (height<104) return;
    RECT r=monitor_rect(width,height);
    int w=r.right-r.left,h=r.bottom-r.top;
    int a=clamp(doc.width*w/1920,24,w-4),b=clamp(doc.height*h/1080,15,h-4);
    int x=r.left+(w-a)*doc.startX/100,y=r.top+(h-b)*doc.startY/100;
    box(dc,r.left-3,r.top-3,w+6,h+6,line);
    box(dc,r.left,r.top,w,h,back);
    box(dc,x,y,a,b,tile); outline(dc,x,y,a,b,blue); box(dc,x,y,a,5,blue);
    const Slot *tip=&uiFormLayout_instruction;
    label(dc,tip->x,height+tip->y-uiFormLayoutHeight,width+tip->w-uiFormLayoutWidth,tip->h,tip->text,muted,1);
}
static void start_position(int x,int y,int width,int height) {
    RECT r=monitor_rect(width,height);
    int w=r.right-r.left,h=r.bottom-r.top;
    int a=clamp(doc.width*w/1920,24,w-4),b=clamp(doc.height*h/1080,15,h-4);
    doc.startX=clamp((x-r.left-a/2)*100/max(1,w-a),0,100);
    doc.startY=clamp((y-r.top-b/2)*100/max(1,h-b),0,100);
    if (!dirty) { dirty=1; title(); }
    InvalidateRect(pane[LAYOUT],NULL,FALSE);
}
static void panel_click(int id,int x,int y,int width,int height,int kind);
static LRESULT CALLBACK dock_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_NCCREATE) SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
    int id=(int)GetWindowLongPtrW(w,GWLP_USERDATA);
    RECT r; GetClientRect(w,&r);
    int width=logical(r.right),height=logical(r.bottom);
    int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    int split=60+rows_for(height)*29;
    int k=y>=60 && y<split?toolTop+(y-60)/29:-1;
    k=k>=0 && k<NT?toolRows[k].kind:-1;
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
        if(scale && paneSpec[id]->count) resize_fields(paneSpec[id],width,height);
        if (id==PROPERTIES && sheet) { close_cell(1); arrange_sheet(width,height); }
        return 0;
    case WM_GETMINMAXINFO:
        if (floating[id]) ((MINMAXINFO *)lp)->ptMinTrackSize=(POINT){dip(dockWidth(id)),dip(id==PROPERTIES?310:id==TOOLS?375:166)};
        return 0;
    case WM_COMMAND:
        if(designer_notify(paneSpec[id],wp,lp) || id>=FIRST_PANE) return 0;
        return SendMessageW(frame,msg,wp,lp);
    case WM_DRAWITEM: case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORBTN:
        if(id==PROPERTIES && msg!=WM_DRAWITEM) { LRESULT brush; if(prop_color((HWND)lp,(HDC)wp,&brush)) return brush; }
        return SendMessageW(frame,msg,wp,lp);
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps);
        HDC dc=begin_buffer(&panelBuffer[id],target,ps.rcPaint); SetBkMode(dc,TRANSPARENT);
        box(dc,0,0,width,height,panel);
        box(dc,0,0,width,28,tile);
        label(dc,10,0,width-61,28,panelSlot[id]->text,ink,2);
        flat(dc,width-52,0,25,28,floating[id]?PIN_ICON:FLOAT_ICON,1);
        label(dc,width-27,0,26,28,L"×",ink,1);
        if (id==TOOLS) toolbox_draw(dc,width,height);
        if (id==PROJECT) project_draw(dc,width,height);
        if (id==LAYOUT) layout_draw(dc,width,height);
        draw_bars(dc,id,width,height);
        if (id==PROPERTIES) {
            RECT thumb;
            rule_rows(dc,width,page_rows(height)); box(dc,0,58,width,1,line);
            box(dc,0,height-help_height(height),width,1,line);
            if(thumb_rect(width,height,&thumb)) box(dc,thumb.left,thumb.top,5,thumb.bottom-thumb.top,thumbDrag>=0?blue:muted);
        }
        present_buffer(&panelBuffer[id],dc,target,ps.rcPaint);
        EndPaint(w,&ps); return 0;
    }
    case WM_SETCURSOR: {
        POINT p; GetCursorPos(&p); ScreenToClient(w,&p); int cx=logical(p.x),cy=logical(p.y);
        if(LOWORD(lp)!=HTCLIENT || (HWND)wp!=w) break;
        PCWSTR shape=NULL;
        if(id==PROPERTIES) { if(abs(cy-height+help_height(height))<5) shape=IDC_SIZENS; else if(on_names(cx) && cy>=ROWS_TOP && cy<height-help_height(height)) shape=IDC_SIZEWE; }
        if(id==TOOLS && height>=380 && cy>=split && cy<split+28) shape=IDC_SIZENS;
        if(!shape) break;
        SetCursor(LoadCursorW(NULL,shape)); return TRUE;
    }
    case WM_CAPTURECHANGED: if((HWND)lp!=w) { if(listDrag) InvalidateRect(w,NULL,FALSE); listDrag=toolDrag=nameDrag=helpDrag=0; }
        if(moving==id && (HWND)lp!=w) { moving=-1; show_drop(NULL); } return 0;
    case WM_CLOSE: hidden[id]=1; arrange(); return 0;
    case WM_MOUSEWHEEL:
        if(id==PROPERTIES) { hide_tip(); scroll_rows(-GET_WHEEL_DELTA_WPARAM(wp)/40); return 0; }
        if(id==PROJECT) { *(hostFile>=0?&hostTop:&treeTop)-=GET_WHEEL_DELTA_WPARAM(wp)/40; InvalidateRect(w,NULL,FALSE); return 0; }
        if (id==TOOLS) {
            POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}; ScreenToClient(w,&pt);
            if (logical(pt.y)<split) toolTop-=GET_WHEEL_DELTA_WPARAM(wp)/40;
            else outlineStart-=GET_WHEEL_DELTA_WPARAM(wp)/120;
            InvalidateRect(w,NULL,FALSE);
        }
        return 0;
    case WM_RBUTTONUP: hide_tip(); panel_click(id,x,y,width,height,k); return 0;
    case WM_LBUTTONDBLCLK:
        if (y<28) { dock_panel(id,!floating[id]); return 0; }
        if(x>=width-10 && grab_list(id,x,y,width,height)) return 0;
        if(id==PROPERTIES && on_names(x) && y>=ROWS_TOP && y<height-help_height(height)-4) { nameWidth=0; arrange_properties_now(); return 0; }
        if(id==PROPERTIES && abs(y-height+help_height(height))<5) { helpHeight=0; arrange_properties_now(); return 0; }
        if(id==TOOLS && height>=380 && y>=split && y<split+28) { toolShare=0; InvalidateRect(w,NULL,FALSE); return 0; }
        if(id==PROJECT && y>=uiExplorer_files.y) return 0;
        if (id==TOOLS && k>=0) { tool=-1; command(INSERT0+k); }
        else if (id==TOOLS && y>=split+31 && current()) open_event();
        return 0;
    case WM_LBUTTONDOWN:
        SetFocus(w);
        if (y<28) {
            if (x>=width-27) { hidden[id]=1; arrange(); return 0; }
            if (x>=width-52) { dock_panel(id,!floating[id]); return 0; }
            GetCursorPos(&origin); startDrag=id; SetCapture(w); return 0;
        }
        if(grab_list(id,x,y,width,height)) return 0;
        if(id==PROPERTIES) {
            RECT thumb;
            if(abs(y-height+help_height(height))<5) { helpDrag=1; SetCapture(w); return 0; }
            if(on_names(x) && y>=ROWS_TOP) { nameDrag=1; SetCapture(w); return 0; }
            if(x>=width-9 && y>=ROWS_TOP && thumb_rect(width,height,&thumb)) {
                thumbDrag=y>=thumb.top && y<thumb.bottom?y-thumb.top:(thumb.bottom-thumb.top)/2;
                SetCapture(w); drag_thumb(y,height); InvalidateRect(w,NULL,FALSE);
            }
        } else if (id==PROJECT) {
            if(hostFile>=0) { if(y>=uiExplorer_files.y) host_open(hostTop+(y-uiExplorer_files.y)/26); else surface_picker(w); return 0; }
            if(closed) return 0;
            if(y>=uiExplorer_files.y) {
                int all=tree_rows(),j=treeTop+(y-uiExplorer_files.y)/26; if(j>=all) return 0;
                TreeRow row=tree[j];
                if(row.kind==ROW_EXTRA) open_extra(row.page);
                else if(row.kind==TREE_FILE) goto_page(row.page,row.part);
                else if(x<30) pages[row.page].fold=form_open(row.page)?-1:1;
                else { pages[row.page].fold=1; goto_page(row.page,0); }
                InvalidateRect(w,NULL,FALSE); return 0;
            }
            if (!plain() && x>=width-uiExplorerWidth+uiExplorer_previous.x) { command(x<width-uiExplorerWidth+uiExplorer_next.x?PREVFORM:x<width-uiExplorerWidth+uiExplorer_create.x?NEXTFORM:ADDFORM); }
            else if (!plain() && x>28) form_picker(w);
            else { projectFold=!projectFold; InvalidateRect(w,NULL,FALSE); }
        } else if (id==TOOLS) {
            if (y<60 && x>=width-uiToolboxWidth+uiToolbox_up.x) { toolTop+=x>=width-uiToolboxWidth+uiToolbox_down.x?4:-4; InvalidateRect(w,NULL,FALSE); }
            else if (k>=0) { hide_tip(); note(help_for(tools[k].type)->help); if (view) switch_view(0); tool=k; SetCapture(w); redraw(); }
            else if(y>=split && y<split+28 && height>=380) { toolDrag=1; SetCapture(w); }
            else if (y>=split+31) {
                int i=(y-split-31)/26+outlineStart-1;
                if (i>=-1 && i<doc.count) { if(view) switch_view(0); select_item(i); }
            }
        } else if (id==LAYOUT && height>104) {
            remember(); layoutDrag=1; SetCapture(w); start_position(x,y,width,height);
        }
        return 0;
    case WM_MOUSELEAVE:
        hide_tip();
        if (id==TOOLS && hot>=0) { damage(w,4,60+(tool_row(hot)-toolTop)*29,width-8,29); hot=-1; }
        return 0;
    case WM_MOUSEMOVE: {
        POINT pt; GetCursorPos(&pt);
        if(id==PROPERTIES && thumbDrag>=0) { drag_thumb(y,height); return 0; }
        if(listDrag) { drag_list(id,y,height); return 0; }
        if(toolDrag) { toolShare=clamp((y-60)/29,3,max(3,min(NT,(height-150)/29))); InvalidateRect(w,NULL,FALSE); return 0; }
        if(id==PROPERTIES && nameDrag) { drag_names(x); return 0; }
        if(id==PROPERTIES && helpDrag) { helpHeight=clamp(height-y,30,max(30,height-ROWS_TOP-3*sheetStep)); close_cell(1); arrange_properties_now(); UpdateWindow(w); return 0; }
        if(id==TOOLS && tool<0) hover_tip(w,k>=0?help_for(tools[k].type)->help:NULL,k>=0?k:-2);
        if (startDrag==id && (abs(pt.x-origin.x)>5 || abs(pt.y-origin.y)>5)) {
            startDrag=-1;
            if (!floating[id]) { dock_panel(id,1); SetCapture(w); }
            moving=id;
        }
        if (moving==id) {
            SetWindowPos(w,HWND_TOP,pt.x-dip(64),pt.y-dip(14),0,0,SWP_NOSIZE|SWP_NOACTIVATE);
            Drop d; int found=drop_under(&d); show_drop(found?&d:NULL); if(found) SetWindowPos(w,HWND_TOP,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
            note(found?d.where==DROP_TAB?L"Release to add this panel as a tab.    •    Ctrl keeps it floating":L"Release to dock here.    •    Ctrl keeps it floating":L"Move over a panel or to an edge of the designer to dock. Double-click the title to put it back.");
        } else if (id==LAYOUT && layoutDrag) start_position(x,y,width,height);
        else if (id==TOOLS) {
            if (tool>=0 && GetCapture()==w) {
                ScreenToClient(canvas,&pt);
                SendMessageW(canvas,WM_MOUSEMOVE,wp,MAKELPARAM(pt.x,pt.y));
            } else if (hot!=k) {
                TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,w,0}; TrackMouseEvent(&track);
                if (hot>=0) damage(w,4,60+(tool_row(hot)-toolTop)*29,width-8,29);
                if (k>=0) damage(w,4,60+(tool_row(k)-toolTop)*29,width-8,29);
                hot=k;
            }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        startDrag=thumbDrag=-1; layoutDrag=listDrag=toolDrag=nameDrag=helpDrag=0;
        if (moving==id) {
            Drop d; int found=drop_under(&d); moving=-1; show_drop(NULL);
            if(found) { ReleaseCapture(); drop_panel(id,&d); note(L"Panel docked. Drag the gaps between the panels to resize them."); return 0; }
        } else if (id==TOOLS && tool>=0 && GetCapture()==w) {
            MapWindowPoints(w,canvas,&p,1);
            if (p.x>=0 && p.x<dip(cw) && p.y>=0 && p.y<dip(ch))
                SendMessageW(canvas,WM_LBUTTONUP,wp,MAKELPARAM(p.x,p.y));
            else if (k<0) tool=-1;
        }
        ReleaseCapture(); redraw(); return 0;
    }
    }
    return DefWindowProcW(w,msg,wp,lp);
}
static void create_shell(void) {
    WNDCLASSW cls={0};
    cls.hInstance=GetModuleHandleW(NULL); cls.hCursor=LoadCursorW(NULL,IDC_ARROW);
    cls.lpfnWndProc=chrome_proc; cls.lpszClassName=L"VCCommands";
    RegisterClassW(&cls);
    header=CreateWindowW(cls.lpszClassName,uiMain_chrome.text,WS_CHILD,0,0,1,1,frame,NULL,cls.hInstance,NULL);
    cls.lpfnWndProc=dock_proc; cls.lpszClassName=L"VCToolWindow"; cls.style=CS_DBLCLKS;
    RegisterClassW(&cls);
    index_actions();
    panelSlot=shell_memory(PANELS,sizeof *panelSlot);
    const Slot *slots[]={&uiMain_toolbox,&uiMain_explorer,&uiMain_inspector,&uiMain_layout};
    for(int i=0;i<PANELS;i++) panelSlot[i]=i<FIRST_PANE?slots[i]:&paneSpec[i]->box;
    default_docks();
    for (int i=0;i<PANELS;i++) pane[i]=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_CONTROLPARENT,
        cls.lpszClassName,panelSlot[i]->text,WS_CHILD|WS_CLIPCHILDREN,0,0,1,1,frame,NULL,cls.hInstance,(void *)(INT_PTR)i);
    for(int i=0;i<PANELS;i++) pane_fields(pane[i],paneSpec[i]);
    pane_fields(frame,rootSpec);
    pane_fields(canvas,editorSpec);
    SetParent(heading,pane[PROPERTIES]); SetParent(hint,pane[PROPERTIES]);
    for (int i=0;i<PROPS;i++) { SetParent(labels[i],pane[PROPERTIES]); SetParent(prop[i],pane[PROPERTIES]); }
    create_sheet();
}

/* Layout preferences stay outside source files. Ignore disconnected monitors. */
void workspace_settings(int save) {
    if(!options.remember) return;
    panel_settings(save);
    FILE *f=_wfopen(L"build\\workspace.ini",save?L"w":L"r");
    if (!f) return;
    if (save) fprintf(f,"%d %d %d\n",toolbar,layoutBar,grid);
    else {
        int a,b,g;
        if (fscanf(f,"%d %d %d",&a,&b,&g)!=3) { fclose(f); return; }
        toolbar=!!a; layoutBar=!!b; grid=g==1?1:(int)options.gridSize;
    }
    /* Legacy preferences have four positional rows. Store additions by
       stable slot so a changed build cannot inherit another pane's state. */
    for (int i=0;i<FIRST_PANE;i++) {
        RECT r; GetWindowRect(pane[i],&r);
        if (save) fprintf(f,"%d %d %ld %ld %ld %ld\n",hidden[i],floating[i],r.left,r.top,r.right,r.bottom);
        else {
            int hide,detach;
            if (fscanf(f,"%d %d %ld %ld %ld %ld",&hide,&detach,&r.left,&r.top,&r.right,&r.bottom)!=6) break;
            hidden[i]=!!hide;
            if (detach && MonitorFromRect(&r,MONITOR_DEFAULTTONULL) && r.right>r.left && r.bottom>r.top) {
                dock_panel(i,1);
                SetWindowPos(pane[i],NULL,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE|SWP_NOZORDER);
            }
        }
    }
    if(save) {
        for(int j=0;j<numberedCount;j++) {
            const ExtSpec *e=builtExtensions+j;
            if(e->kind==EXT_PANE) {
                int i=FIRST_PANE+e->index;
                RECT r; GetWindowRect(pane[i],&r);
                fprintf(f,"%d %d %d %d %ld %ld %ld %ld\n",e->identity,e->kind,hidden[i],floating[i],r.left,r.top,r.right,r.bottom);
            } else if(e->kind==EXT_BAR) fprintf(f,"%d %d %d 0 0 0 0 0\n",e->identity,e->kind,barHidden[e->index]);
        }
    } else {
        int j,k,hide,detach; RECT r;
        while(fscanf(f,"%d%d%d%d%ld%ld%ld%ld",&j,&k,&hide,&detach,&r.left,&r.top,&r.right,&r.bottom)==8) {
            /* Persist file identity, never a compact per-build index. */
            int lo=0,hi=numberedCount;
            while(lo<hi) {
                int mid=lo+(hi-lo)/2;
                if(builtExtensions[mid].identity<j) lo=mid+1; else hi=mid;
            }
            if(lo==numberedCount || builtExtensions[lo].identity!=j || builtExtensions[lo].kind!=k) continue;
            j=lo;
            int n=builtExtensions[j].index;
            if(k==EXT_BAR) barHidden[n]=!!hide;
            if(k!=EXT_PANE) continue;
            int i=FIRST_PANE+n;
            hidden[i]=!!hide;
            if(detach && r.right>r.left && r.bottom>r.top && MonitorFromRect(&r,MONITOR_DEFAULTTONULL)) {
                dock_panel(i,1);
                SetWindowPos(pane[i],NULL,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE|SWP_NOZORDER);
            }
        }
    }
    fclose(f);
    if (!save) arrange();
}
