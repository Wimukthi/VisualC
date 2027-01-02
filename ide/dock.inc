/* Slot pointers remain valid for the process lifetime. The floating
   and docked views share the same HWND, title and designer width. */
static const Slot **panelSlot;
static int moving=-1,startDrag=-1,layoutDrag;
static POINT origin;
static int dockWidth(int i) { return panelSlot[i]->w; }
static int dockHeight(int i) { return i>=FIRST_PANE?panelSlot[i]->h+28:i==TOOLS?610:i==PROJECT?190:i==PROPERTIES?422:218; }
static void dock_panel(int id,int detach) {
    HWND w=pane[id];
    if (floating[id]==detach) return;
    ShowWindow(w,SW_HIDE);
    floating[id]=detach;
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
static int rows_for(int height) { return clamp((height-180)/29,8,NT); }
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
    label(dc,10,28,20,28,projectFold?L"▸":L"▾",ink,1);
    flat(dc,30,28,23,28,PANE0+1,1);
    wchar_t caption[100]; if(plain()) swprintf_s(caption,100,L"%s",settings.name); else swprintf_s(caption,100,L"%s%d  %s",first==active+1?L"★ ":L"",active+1,doc.title);
    label(dc,54,28,width-(plain()?60:145),28,caption,ink,2);
    if(!plain()) {
    dock_label(dc,&uiExplorer_previous,width-uiExplorerWidth,blue,3);
    dock_label(dc,&uiExplorer_next,width-uiExplorerWidth,blue,3);
    dock_label(dc,&uiExplorer_create,width-uiExplorerWidth,blue,3);
    }
    if (projectFold) return;
    wchar_t layoutName[32],codeName[32]; swprintf_s(layoutName,32,L"Form%d.form",active+1);
    page_file(codeName,32,settings.kind,active,1); wchar_t headerName[32]; page_file(headerName,32,settings.kind,active,2);
    PCWSTR files[]={layoutName,codeName,headerName};
    for (int i=plain();i<3;i++) {
        int y=uiExplorer_files.y+(i-plain())*26;
        if (i==view) { box(dc,4,y,width-8,26,tile); box(dc,4,y,3,26,blue); }
        flat(dc,42,y,28,26,i?CODE:DESIGN,1);
        label(dc,74,y,width-80,26,files[i],ink,0);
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
        if (id==PROPERTIES) {
            RECT thumb;
            rule_rows(dc,width); box(dc,0,58,width,1,line);
            box(dc,0,height-HELP_HEIGHT,width,1,line);
            if(thumb_rect(width,height,&thumb)) box(dc,thumb.left,thumb.top,5,thumb.bottom-thumb.top,thumbDrag>=0?blue:muted);
        }
        present_buffer(&panelBuffer[id],dc,target,ps.rcPaint);
        EndPaint(w,&ps); return 0;
    }
    case WM_CLOSE: hidden[id]=1; arrange(); return 0;
    case WM_MOUSEWHEEL:
        if(id==PROPERTIES) { hide_tip(); scroll_rows(-GET_WHEEL_DELTA_WPARAM(wp)/40); return 0; }
        if(id==PROJECT && hostFile>=0) { hostTop-=GET_WHEEL_DELTA_WPARAM(wp)/40; InvalidateRect(w,NULL,FALSE); return 0; }
        if (id==TOOLS) {
            POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}; ScreenToClient(w,&pt);
            if (logical(pt.y)<split) toolTop-=GET_WHEEL_DELTA_WPARAM(wp)/40;
            else outlineStart-=GET_WHEEL_DELTA_WPARAM(wp)/120;
            InvalidateRect(w,NULL,FALSE);
        }
        return 0;
    case WM_LBUTTONDBLCLK:
        if (y<28) { dock_panel(id,!floating[id]); return 0; }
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
        if(id==PROPERTIES) {
            RECT thumb;
            if(x>=width-9 && y>=ROWS_TOP && thumb_rect(width,height,&thumb)) {
                thumbDrag=y>=thumb.top && y<thumb.bottom?y-thumb.top:(thumb.bottom-thumb.top)/2;
                SetCapture(w); drag_thumb(y,height); InvalidateRect(w,NULL,FALSE);
            }
        } else if (id==PROJECT) {
            if(hostFile>=0) { if(y>=uiExplorer_files.y) host_open(hostTop+(y-uiExplorer_files.y)/26); else surface_picker(w); return 0; }
            if(plain() && y>=uiExplorer_files.y) { int row=1+(y-uiExplorer_files.y)/26; if(!projectFold && row<3) switch_view(row); return 0; }
            if (!plain() && y<uiExplorer_files.y && x>=width-uiExplorerWidth+uiExplorer_previous.x) { command(x<width-uiExplorerWidth+uiExplorer_next.x?PREVFORM:x<width-uiExplorerWidth+uiExplorer_create.x?NEXTFORM:ADDFORM); }
            else if (!plain() && y<uiExplorer_files.y && x>28) form_picker(w);
            else if (y<uiExplorer_files.y) { projectFold=!projectFold; InvalidateRect(w,NULL,FALSE); }
            else if (!projectFold && y<uiExplorer_files.y+78) switch_view((y-uiExplorer_files.y)/26);
        } else if (id==TOOLS) {
            if (y<60 && x>=width-uiToolboxWidth+uiToolbox_up.x) { toolTop+=x>=width-uiToolboxWidth+uiToolbox_down.x?4:-4; InvalidateRect(w,NULL,FALSE); }
            else if (k>=0) { hide_tip(); note(help_for(tools[k].type)->help); if (view) switch_view(0); tool=k; SetCapture(w); redraw(); }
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
        if(id==TOOLS && tool<0) hover_tip(w,k>=0?help_for(tools[k].type)->help:NULL,k>=0?k:-2);
        if (startDrag==id && (abs(pt.x-origin.x)>5 || abs(pt.y-origin.y)>5)) {
            startDrag=-1; moving=id;
            if (!floating[id]) { dock_panel(id,1); SetCapture(w); }
        }
        if (moving==id) {
            SetWindowPos(w,HWND_TOP,pt.x-dip(64),pt.y-dip(14),0,0,SWP_NOSIZE|SWP_NOACTIVATE);
            note(L"Release near the workspace edge to dock, or double-click the title to restore.");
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
        startDrag=thumbDrag=-1; layoutDrag=0;
        if (moving==id) {
            moving=-1; MapWindowPoints(w,frame,&p,1);
            if (p.y>=0 && p.y<dip(fullHeight) && p.x>=0 && p.x<dip(fullWidth) &&
                (id==TOOLS?p.x<dip(160):p.x>dip(fullWidth-200))) dock_panel(id,0);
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
    const Slot *docks[]={&uiMain_toolbox,&uiMain_explorer,&uiMain_inspector,&uiMain_layout};
    for(int i=0;i<PANELS;i++) panelSlot[i]=i<FIRST_PANE?docks[i]:&paneSpec[i]->box;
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
