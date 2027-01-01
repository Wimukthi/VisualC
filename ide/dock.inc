static PCWSTR panelName[]={L"Toolbox",L"Project Explorer",L"Properties",L"Form Layout"};
static int moving=-1,startDrag=-1,layoutDrag;
static POINT origin;
static int dockWidth(int i) { return i==TOOLS?196:294; }
static int dockHeight(int i) { return i==TOOLS?610:i==PROJECT?190:i==PROPERTIES?422:218; }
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
static int rows_for(int height) { return clamp((height-180)/29,8,NT); }
static void form_picker(HWND w) {
    HMENU list=CreatePopupMenu();
    Action choices[FORM_LIMIT+1]={0}; wchar_t captions[FORM_LIMIT][128];
    HBRUSH menuBrush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,menuBrush}; SetMenuInfo(list,&info);
    for (int i=0;i<forms;i++) {
        swprintf_s(captions[i],128,L"%sForm%d    %s%s",i==active?L"•  ":L"",i+1,i==active?doc.title:pages[i].layout.title,i+1==first?L"   ★":L"");
        choices[i]=(Action){OPEN,captions[i],NULL};
        AppendMenuW(list,MF_OWNERDRAW,i+1,(PCWSTR)&choices[i]);
    }
    AppendMenuW(list,MF_SEPARATOR,0,NULL);
    choices[forms]=(Action){NEW,L"Add Form…",NULL};
    AppendMenuW(list,MF_OWNERDRAW,100,(PCWSTR)&choices[forms]);
    POINT p={dip(30),dip(56)}; ClientToScreen(w,&p);
    int pick=TrackPopupMenu(list,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,header,NULL);
    DestroyMenu(list); DeleteObject(menuBrush);
    if (pick==100) command(ADDFORM); else if (pick) goto_page(pick-1,0);
}
static void project_draw(HDC dc,int width,int height) {
    if(hostFile>=0) {
        int rows=max(1,(height-56)/26);
        hostTop=clamp(hostTop,0,max(0,HOST_COUNT-rows));
        flat(dc,8,28,26,28,PANE0+1,1);
        label(dc,40,28,width-48,28,L"VisualC    /    Source",ink,2);
        for(int j=0;j<rows && j+hostTop<HOST_COUNT;j++) {
            int i=j+hostTop,y=56+26*j;
            if(i==hostFile) { box(dc,3,y,width-6,26,tile); box(dc,3,y,3,26,blue); }
            flat(dc,12,y,28,26,i?CODE:DESIGN,1);
            label(dc,46,y,width-50,26,host_files[i],i==hostFile?blue:ink,0);
        }
        return;
    }
    label(dc,10,28,20,28,projectFold?L"▸":L"▾",ink,1);
    flat(dc,30,28,23,28,PANE0+1,1);
    wchar_t caption[100]; swprintf_s(caption,100,L"%s%d  %s",first==active+1?L"★ ":L"",active+1,doc.title);
    label(dc,54,28,width-145,28,caption,ink,2);
    label(dc,width-85,28,28,28,L"‹",blue,3); label(dc,width-57,28,28,28,L"›",blue,3);
    label(dc,width-29,28,28,28,L"+",blue,3);
    if (projectFold) return;
    wchar_t layoutName[32],codeName[32]; swprintf_s(layoutName,32,L"Form%d.form",active+1);
    swprintf_s(codeName,32,L"Form%d.c",active+1);
    PCWSTR files[]={layoutName,codeName,L"state.h"};
    for (int i=0;i<3;i++) {
        int y=56+i*26;
        if (i==view) { box(dc,4,y,width-8,26,tile); box(dc,4,y,3,26,blue); }
        flat(dc,42,y,28,26,i?CODE:DESIGN,1);
        label(dc,74,y,width-80,26,files[i],ink,0);
    }
}
static void toolbox_draw(HDC dc,int width,int height) {
    int shown=rows_for(height),split=60+shown*29;
    label(dc,12,30,width-74,26,L"Controls",muted,2);
    label(dc,width-64,30,30,26,L"▲",blue,1); label(dc,width-34,30,30,26,L"▼",blue,1);
    toolTop=clamp(toolTop,0,NT-shown);
    for (int i=toolTop;i<toolTop+shown;i++) {
        int y=60+(i-toolTop)*29;
        if (i==hot || i==tool) box(dc,5,y,width-10,28,tile);
        if (i==tool) box(dc,5,y,3,28,blue);
        flat(dc,10,y,32,28,INSERT0+i,1);
        label(dc,49,y,width-52,28,i==7?L"Multiline":tools[i].type,ink,0);
    }
    if (height<380) return;
    box(dc,0,split,width,28,tile);
    label(dc,10,split,width-16,28,L"Document Outline",ink,2);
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
    int mw=min(width-32,(height-64)*16/9),mh=mw*9/16;
    int x=(width-mw)/2;
    return (RECT){x,36,x+mw,36+mh};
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
    label(dc,3,height-26,width-6,24,L"Drag to set startup position",muted,1);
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
static void arrange_properties(int width,int height) {
    int step=clamp((height-64)/PROPS,21,32);
    place(heading,9,30,width-18,28,1);
    for (int i=0;i<PROPS;i++) {
        int y=62+i*step;
        place(labels[i],12,y,76,step-1,1);
        place(prop[i],92,y,width-101,step-1,1);
    }
    place(hint,10,72+step*PROPS,width-20,48,height>=120+step*PROPS);
}
static LRESULT CALLBACK dock_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_NCCREATE) SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
    int id=(int)GetWindowLongPtrW(w,GWLP_USERDATA);
    RECT r; GetClientRect(w,&r);
    int width=logical(r.right),height=logical(r.bottom);
    int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    int split=60+rows_for(height)*29;
    int k=y>=60 && y<split?toolTop+(y-60)/29:-1;
    if (k>=NT) k=-1;
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
        if (id==PROPERTIES && prop[PROPS-1]) arrange_properties(width,height);
        return 0;
    case WM_GETMINMAXINFO:
        if (floating[id]) ((MINMAXINFO *)lp)->ptMinTrackSize=(POINT){dip(dockWidth(id)),dip(id==PROPERTIES?310:id==TOOLS?375:166)};
        return 0;
    case WM_COMMAND: case WM_DRAWITEM: case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC:
        return SendMessageW(frame,msg,wp,lp);
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps);
        HDC dc=begin_buffer(&panelBuffer[id],target,ps.rcPaint); SetBkMode(dc,TRANSPARENT);
        box(dc,0,0,width,height,panel);
        box(dc,0,0,width,28,tile);
        label(dc,10,0,width-61,28,panelName[id],ink,2);
        flat(dc,width-52,0,25,28,floating[id]?PIN_ICON:FLOAT_ICON,1);
        label(dc,width-27,0,26,28,L"×",ink,1);
        if (id==TOOLS) toolbox_draw(dc,width,height);
        if (id==PROJECT) project_draw(dc,width,height);
        if (id==LAYOUT) layout_draw(dc,width,height);
        if (id==PROPERTIES) { box(dc,0,58,width,1,line); box(dc,89,61,1,min(256,height-68),line); }
        present_buffer(&panelBuffer[id],dc,target,ps.rcPaint);
        EndPaint(w,&ps); return 0;
    }
    case WM_CLOSE: hidden[id]=1; arrange(); return 0;
    case WM_MOUSEWHEEL:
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
        if (id==PROJECT) {
            if(hostFile>=0) { if(y>=56) host_open(hostTop+(y-56)/26); return 0; }
            if (y<56 && x>=width-85) { command(x<width-57?PREVFORM:x<width-29?NEXTFORM:ADDFORM); }
            else if (y<56 && x>28) form_picker(w);
            else if (y<56) { projectFold=!projectFold; InvalidateRect(w,NULL,FALSE); }
            else if (!projectFold && y<134) switch_view((y-56)/26);
        } else if (id==TOOLS) {
            if (y<60 && x>=width-64) { toolTop+=x>=width-34?4:-4; InvalidateRect(w,NULL,FALSE); }
            else if (k>=0) { if (view) switch_view(0); tool=k; SetCapture(w); redraw(); }
            else if (y>=split+31) {
                int i=(y-split-31)/26+outlineStart-1;
                if (i>=-1 && i<doc.count) { switch_view(0); select_item(i); }
            }
        } else if (id==LAYOUT && height>104) {
            remember(); layoutDrag=1; SetCapture(w); start_position(x,y,width,height);
        }
        return 0;
    case WM_MOUSELEAVE:
        if (id==TOOLS && hot>=0) { damage(w,4,60+(hot-toolTop)*29,width-8,29); hot=-1; }
        return 0;
    case WM_MOUSEMOVE: {
        POINT pt; GetCursorPos(&pt);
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
                if (hot>=0) damage(w,4,60+(hot-toolTop)*29,width-8,29);
                if (k>=0) damage(w,4,60+(k-toolTop)*29,width-8,29);
                hot=k;
            }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        startDrag=-1; layoutDrag=0;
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
    header=CreateWindowW(cls.lpszClassName,L"Menus and toolbar",WS_CHILD,0,0,1,1,frame,NULL,cls.hInstance,NULL);
    cls.lpfnWndProc=dock_proc; cls.lpszClassName=L"VCToolWindow"; cls.style=CS_DBLCLKS;
    RegisterClassW(&cls);
    for (int i=0;i<PANELS;i++) pane[i]=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_CONTROLPARENT,
        cls.lpszClassName,panelName[i],WS_CHILD|WS_CLIPCHILDREN,0,0,1,1,frame,NULL,cls.hInstance,(void *)(INT_PTR)i);
    SetParent(heading,pane[PROPERTIES]); SetParent(hint,pane[PROPERTIES]);
    for (int i=0;i<PROPS;i++) { SetParent(labels[i],pane[PROPERTIES]); SetParent(prop[i],pane[PROPERTIES]); }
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
    for (int i=0;i<PANELS;i++) {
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
    fclose(f);
    if (!save) arrange();
}
