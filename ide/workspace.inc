

static void update_field(HWND w,PCWSTR value) {
    wchar_t text[320]; GetWindowTextW(w,text,_countof(text));
    if(wcscmp(text,value)) SetWindowTextW(w,value);
}
/* Updating the inspector sends normal edit notifications. The loading
   guard prevents that feedback from creating phantom undo entries. */
static void sync_props(void) {
    Widget *a=current();
    loading++;
    wchar_t text[80]; swprintf_s(text,80,L"%s     •     %s",a?a->name:L"Main",a?a->kind:L"Form");
    if(picks()>1) swprintf_s(text,80,L"%d controls     •     %s",picks(),a->name);
    update_field(heading,text);
    for (int i=0;i<PROPS;i++) {
        wchar_t buf[256]=L"";
        if (i==0) wcscpy(buf,a?a->name:L"Main");
        if (i==1) wcscpy(buf,a?a->text:doc.title);
        if (i>=2 && i<=5) {
            int n=i==2?(a?a->x:0):i==3?(a?a->y:0):i==4?(a?a->w:doc.width):(a?a->h:doc.height);
            swprintf_s(buf,256,L"%d",n);
        }
        if (i==6 && a) wcscpy(buf,a->anchor);
        if (i==7 && a) swprintf_s(buf,256,L"%s  →",a->event[0]=='-'?tools[type_of(a->kind)].event:a->event);
        if (i==7 && !a && hostFile<0) swprintf_s(buf,256,L"%s  →",*doc.load?doc.load:L"load");
        if (i==8 && a) wcscpy(buf,a->binding);
        update_field(prop[i],buf);
        EnableWindow(prop[i],i==8?(a && (type_of(a->kind)==1 || type_of(a->kind)==2 || type_of(a->kind)==3 || type_of(a->kind)==7 || type_of(a->kind)==KT_NUMBER || type_of(a->kind)==KT_DATE)):(a || i==1 || i==4 || i==5 || (i==7 && hostFile<0)));
    }
    PCWSTR tip=a && (type_of(a->kind)==5 || type_of(a->kind)==6)?
        L"Separate list items with |":L"Anchor: x stretch width, y height,\r\nr pin right, b pin bottom, - fixed.";
    if (a) {
        int k=type_of(a->kind);
        PCWSTR prompt=hostFile<0?NULL:k==13?L"Interval in milliseconds (10 or more)":k==9||k==10?L"PNG, JPG or BMP. Relative to the project folder":
            k==11||k==12?L"Initial scroll position, 0 to 100":k==15?L"Folder path":k==16?L"File pattern, e.g. *.txt":
            k==17?L"Ellipse or Rectangle":k==19?L"sqlite:database.db|table or pipe-separated records":k==20?L"Paste rich text or embedded content at runtime":k==21?L"Registered x64 control ProgID or CLSID":k==1||k==2||k==3||k==7?L"Binding: data1.column_name":NULL;
        if (prompt) tip=prompt;
        update_field(labels[1],hostFile<0?help_for(a->kind)->caption:propertyKey[1]->text);
    } else update_field(labels[1],L"Title");
    /* Self-host buttons have a command in place of a database binding.
       Keep the underlying widget format identical to application forms. */
    int action=binds_action(a);
    update_field(labels[8],(command_surface() || action)?L"Command":propertyKey[8]->text);
    if(hostFile>=0) {
        EnableWindow(prop[8],action);
        if(a) update_field(prop[7],action?L"Choose action…":L"View C →");
        tip=command_surface()?L"Button = command. Label = separator. Double-click for C.":L"Double-click to open the native C implementation.";
    }
    if(design_kind()==EXT_COMMAND && !a) {
        EnableWindow(prop[7],TRUE); update_field(prop[7],L"Edit C handler…");
    }
    if(design_kind()==EXT_COMMAND) tip=L"Top to bottom: Button runs an action. Label writes status.";
    if(design_kind()==EXT_PANE) tip=L"Choose an action for buttons, check boxes or radio buttons.";
    update_field(hint,tip);
    loading--;
    if(!sheet) return;
    /* A new selection starts at the top of its list. */
    static Widget *shown; static int shownForm=-1;
    if(shown!=a || shownForm!=active) { if(sheetEditing>=0) close_cell(0); shown=a; shownForm=active; sheetAt=-1; if(GetFocus()!=sheet) propTop=min(propTop,PROPS); }
    collect_rows(); describe_row(); arrange_properties_now();
}
/* Validate the complete field when focus leaves it. Invalid intermediate
   input is common while typing a dimension or renaming a control. */
static void commit(int i) {
    if (loading || i<0 || i==7 || i>=PROPS || !SendMessageW(prop[i],EM_GETMODIFY,0,0)) return;
    SendMessageW(prop[i],EM_SETMODIFY,FALSE,0);
    wchar_t s[230];
    GetWindowTextW(prop[i],s,230);
    Widget *a=current();
    if (!a && i!=1 && i!=4 && i!=5) return;
    if (i==0 && (wcslen(s)>48 || (hostFile<0?!usable_id(s):!valid_id(s)) || taken(s,doc.sel))) {
        note(valid_id(s) && !taken(s,doc.sel) && wcslen(s)<=48?L"Windows headers already use this name. Choose another.":L"Use a unique lowercase C identifier (up to 48 characters)."); sync_props(); return;
    }
    if (i==1 && !a && (!*s || wcslen(s)>60 || wcspbrk(s,L"|\"\\"))) {
        note(L"Enter a short title without pipes, quotes or backslashes."); sync_props(); return;
    }
    if (i==6 && wcslen(s) && (wcslen(s)>3 || s[wcsspn(s,L"xybr-")] || (wcschr(s,'y') && wcschr(s,'b')) || (wcschr(s,'x') && wcschr(s,'r')) || (hostFile>=0 && wcschr(s,'r')))) {
        note(hostFile>=0?L"Use -, x, y, xy, b or xb.":L"Combine x or r with y or b. Use - for a fixed control."); sync_props(); return;
    }
    if (i==1 && a && (type_of(a->kind)==KT_DATE || type_of(a->kind)==KT_CALENDAR) && *s) {
        int y,m,d; wchar_t more;
        if(swscanf(s,L"%4d-%2d-%2d%lc",&y,&m,&d,&more)!=3 || y<1800 || m<1 || m>12 || d<1 || d>31 || (d==31 && (m==4 || m==6 || m==9 || m==11)) || (m==2 && d>28+(y%4==0 && (y%100!=0 || y%400==0)))) {
            note(L"Enter the date as year-month-day, for example 2027-03-15, or leave it empty for today."); sync_props(); return;
        }
    }
    if (i==1 && a && ((type_of(a->kind)>=11 && type_of(a->kind)<=13) || (type_of(a->kind)>=KT_PROGRESS && type_of(a->kind)<=KT_NUMBER))) {
        int timer=type_of(a->kind)==13;
        if (!*s || wcslen(s)>9 || s[wcsspn(s,L"0123456789")] || (timer?_wtoi(s)<10:_wtoi(s)<a->low || _wtoi(s)>max(a->low,a->high?a->high:100))) {
            note(timer?L"Timer interval must be at least 10 milliseconds":L"Enter a value between Minimum and Maximum"); sync_props(); return;
        }
    }
    if(i==8 && binds_action(a) && (*s || !type_of(a->kind)) && !command_info(s)) { note(L"Unknown command. Use Choose action."); sync_props(); return; }
    if (i==8 && !binds_action(a) && *s && (wcslen(s)>110 || !wcschr(s,'.') || s[wcsspn(s,L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")])) {
        note(L"Enter a binding such as data1.name"); sync_props(); return;
    }
    int n=0;
    if (i>=2 && i<=5) {
        if (!*s || wcslen(s)>4 || s[wcsspn(s,L"0123456789")]) { note(L"Enter a positive dimension"); sync_props(); return; }
        n=_wtoi(s);
    }
    remember();
    if (i==0) { rename_holder(a->name,s); wcscpy(a->name,s); note(L"Renamed. Check references in your C code."); }
    if (i==1) wcscpy(a?a->text:doc.title,s);
    if (i==2) a->x=clamp(n,0,doc.width-a->w);
    if (i==3) a->y=clamp(n,0,doc.height-a->h);
    if (i==4 || i==5) {
        if (a) {
            for(int j=0;j<doc.count;j++) if(picked(j)) {
                Widget *b=doc.controls+j;
                if (i==4) b->w=clamp(n,16,doc.width-b->x);
                else b->h=clamp(n,16,doc.height-b->y);
            }
        } else {
            int w=120,h=100;
            for (int j=0;j<doc.count;j++) {
                Widget *b=&doc.controls[j]; w=max(w,b->x+b->w); h=max(h,b->y+b->h);
            }
            if (i==4) doc.width=clamp(n,w,2400);
            else doc.height=clamp(n,h,1600);
        }
    }
    if (i==8) wcscpy(a->binding,s);
    if (i==6) for(int j=0;j<doc.count;j++) if(picked(j)) wcscpy(doc.controls[j].anchor,*s?s:L"-");
    changed();
}
/* Use the catalog, not the visible menu contents. A removed menu entry
   must remain available for reassignment. Each submenu fits a short screen. */
static void assign_command(const struct CommandInfo *item) {
    if(!item || !binds_action(current())) return;
    remember();
    wcscpy(current()->binding,item->key);
    if(wcsstr(path,L"Menu.form") || design_kind())
        wcscpy(current()->text,item->action.name);
    changed();
}
static void pick_command(void) {
    HMENU root=CreatePopupMenu(),group=NULL;
    HBRUSH brush=CreateSolidBrush(panel);
    MENUINFO info={sizeof info,MIM_BACKGROUND,0,0,brush};
    SetMenuInfo(root,&info);
    /* Unsaved running binaries can still wire up newly saved designs. */
    int extras=0;
    for(int i=0;i<designEnd-BASE_FILES;i++) {
        DesignEntry *e=additions+i;
        if(e->kind==EXT_MENU || (design_kind()==EXT_COMMAND && e->kind==EXT_COMMAND)) continue;
        extras++;
        AppendMenuW(root,MF_OWNERDRAW,1001+i,(PCWSTR)&e->info.action);
    }
    if(extras) AppendMenuW(root,MF_SEPARATOR|MF_OWNERDRAW,0,NULL);
    for(int i=0;i<(int)_countof(catalog);i++) {
        if(!(i%14)) {
            group=CreatePopupMenu(); SetMenuInfo(group,&info);
            wchar_t range[160];
            swprintf_s(range,160,L"%s  …  %s",catalog[i].action.name,
                catalog[min(i+13,(int)_countof(catalog)-1)].action.name);
            AppendMenuW(root,MF_POPUP,(UINT_PTR)group,range);
        }
        AppendMenuW(group,MF_OWNERDRAW,i+1,(PCWSTR)&catalog[i].action);
    }
    RECT r; GetWindowRect(prop[7],&r);
    int choice=track_menu(root,TPM_RETURNCMD|TPM_RIGHTALIGN,r.right,r.bottom);
    DestroyMenu(root); DeleteObject(brush);
    if(choice && current()) {
        const struct CommandInfo *item=choice>=1001?&additions[choice-1001].info:catalog+choice-1;
        assign_command(item);
    }
}
/* The design project edits a real translation unit split across .inc files.
   Navigate to the existing implementation instead of appending an unused
   application-style callback to a .form file. RichEdit uses CR offsets. */
static void host_handler(void) {
    if(design_kind()==EXT_COMMAND && !current()) { edit_handler(); return; }
    PCWSTR file=L"ide\\workspace.inc",target=L"static void arrange(";
    wchar_t match[96];
    if(current() && binds_action(current())) {
        for(int i=BASE_FILES;i<designEnd;i++) if(!wcscmp(current()->binding,additions[i-BASE_FILES].key)) {
            host_open(i); return;
        }
    }
    if(design_kind() && !current()) {
        file=L"ide\\custom.inc"; target=L"static void invoke_extension(";
    } else if((current() && binds_action(current())) || command_surface() || design_kind()==EXT_PANE || wcsstr(path,L"MenuBar.form")) {
        file=L"ide\\shell.inc"; target=L"static void command(";
        const struct CommandInfo *action=current()?command_info(current()->binding):NULL;
        if(action) {
            swprintf_s(match,96,L"case %s:",action->symbol);
            target=action->action.id>=INSERT0 && action->action.id<INSERT0+NT?L"id>=INSERT0":match;
        }
    } else if(wcsstr(path,L"Properties.form")) target=L"static void commit(";
    else if(wcsstr(path,L"\\Editor.form")) {
        file=L"ide\\editor.inc"; target=L"static void paint_gutter(";
    } else if(wcsstr(path,L"\\Toolbox.form") || wcsstr(path,L"\\FormLayout.form") || wcsstr(path,L"\\Explorer.form")) {
        file=L"ide\\dock.inc";
        target=wcsstr(path,L"\\Toolbox.form")?L"static void toolbox_draw(":wcsstr(path,L"\\Explorer.form")?L"static void project_draw(":L"static void layout_draw(";
    } else if(hostFile) {
        file=L"ide\\settings.inc";
        target=wcsstr(path,L"About.form")?L"CALLBACK about_dialog(":
               wcsstr(path,L"Project.form")?L"CALLBACK settings_dialog(":
               wcsstr(path,L"Settings.form")?L"CALLBACK options_dialog(":L"CALLBACK settings_dialog(";
    }
    for(int i=0;i<HOST_COUNT;i++) if(!wcscmp(host_files[i],file)) {
        host_open(i);
        if(hostFile!=i) return; /* Save prompt was cancelled. */
        editor_text();
        PCWSTR found=wcsstr(codeText,target);
        if(!found) found=wcsstr(codeText,L"static void command(");
        if(found) {
            int pos=(int)(found-codeText);
            SendMessageW(app->source,EM_SETSEL,pos,pos);
            SendMessageW(app->source,EM_SCROLLCARET,0,0);
        }
        return;
    }
}
/* Go to an event handler and write an empty one when it is missing. */
static void show_handler(PCWSTR fn) {
    wchar_t *body=ensure_handler(fn);
    if(!body) return;
    title();
    /* The code on screen does not have a handler that was just written. */
    if(view==1) { sync_editor(0); textVersion++; revision++; forget_problems(); highlight(); if(options.diagnostics) SetTimer(frame,47,250,NULL); }
    switch_view(1); reveal_code();
    int offset=(int)(body-source[0]);
    for (wchar_t *p=source[0];p<body;p++) if (*p==L'\n' && p>source[0] && p[-1]==L'\r') offset--;
    SendMessageW(app->source,EM_SETSEL,offset,offset);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    note(L"Event handler    •    ui_text(form->label1, L\"Hello\");     |     F7  Design     |     F5  Run");
}
static void open_event(void) {
    if(hostFile>=0) { host_handler(); return; }
    /* Without a selection this is the form itself and its load event. */
    Widget *a=current();
    capture_source();
    wchar_t fn[80];
    if(!a) wcscpy(fn,*doc.load?doc.load:L"form_load");
    else if (a->event[0]=='-') swprintf_s(fn,80,L"%s_%s",a->name,tools[type_of(a->kind)].event);
    else wcscpy(fn,a->event);
    if (wcslen(fn)>=64) { note(L"Shorten the control name first"); return; }
    if(!ensure_handler(fn)) return;
    if(!a && !*doc.load) { remember(); wcscpy(doc.load,fn); changed(); }
    if(a && a->event[0]=='-') { remember(); wcscpy(a->event,fn); changed(); }
    show_handler(fn);
}
/* Compare in parent-client pixels before moving a child. Repositioning
   an unchanged HWND generates unnecessary resize and repaint messages.
   Convert the far edge separately to avoid one-pixel gaps at 125% DPI. */
static int placed; /* Windows that moved, appeared or went away. */
static void place(HWND w,int x,int y,int width,int height,int visible) {
    int shown=(GetWindowLongPtrW(w,GWL_STYLE)&WS_VISIBLE)!=0;
    if (!visible) { if (shown) { ShowWindow(w,SW_HIDE); placed=1; } return; }
    RECT r; GetWindowRect(w,&r); MapWindowPoints(NULL,GetParent(w),(POINT *)&r,2);
    int left=dip(x),top=dip(y),cx=max(1,dip(x+width)-left),cy=max(1,dip(y+height)-top);
    if (!shown || r.left!=left || r.top!=top || r.right-left!=cx || r.bottom-top!=cy) {
        placed=1;
        /* A window that moves must not carry its old pixels along. */
        SetWindowPos(w,NULL,left,top,cx,cy,SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW|(r.left!=left || r.top!=top?SWP_NOCOPYBITS:0));
    }
}
static void arrange(void) {
    if (!scale) return;
    RECT r; GetClientRect(frame,&r);
    /* Panels that open or close move their neighbors. Paint that at once.
       While the window is resized, painting waits for a quiet moment. */
    static RECT prior; int resized=!EqualRect(&prior,&r); prior=r; placed=0;
    fullWidth=logical(r.right); fullHeight=logical(r.bottom);
    /* Main.form is the reference size with Output expanded. Reclaim
       hidden panes for the canvas, and split extra height between the
       three right docks. Floating windows own their screen rectangles. */
    int hostEditor=(hostFile>=0 && view) || plain();
    int shown[FIRST_PANE],right=0;
    for(int i=0;i<PANELS;i++) {
        if(i>=FIRST_PANE) {
            if(hidden[i] || floating[i]) ShowWindow(pane[i],hidden[i]?SW_HIDE:SW_SHOWNA);
            continue;
        }
        if(hostEditor && i!=PROJECT) { shown[i]=0; ShowWindow(pane[i],SW_HIDE); continue; }
        shown[i]=!hidden[i] && !floating[i];
        if(i && shown[i]) right=max(right,uiMainWidth-panelSlot[i]->x);
        if(!shown[i]) ShowWindow(pane[i],hidden[i]?SW_HIDE:SW_SHOWNA);
    }
    const Slot *barSlot=&uiMain_chrome,*toolSlot=&uiMain_toolbox;
    const Slot *code=&uiMain_source,*out=&uiMain_output;
    int dx=fullWidth-uiMainWidth,dy=fullHeight-uiMainHeight;
    int reclaim=(toolbar||layoutBar?0:barSlot->h-30)-strip_space();
    int top=code->y-reclaim,left=shown[TOOLS]?code->x:0;
    int grow=dy+reclaim;
    int upper=shown[PROJECT]?clamp(grow/4,0,60):0;
    int lower=shown[LAYOUT]?clamp(grow/4,0,114):0;
    int before=shown[PROJECT]?0:uiMain_inspector.y-uiMain_explorer.y;
    int after=shown[LAYOUT]?0:uiMain_layout.y+uiMain_layout.h-uiMain_inspector.y-uiMain_inspector.h;
    if(shown[TOOLS]) place(pane[TOOLS],toolSlot->x,toolSlot->y-reclaim,toolSlot->w,toolSlot->h+grow,1);
    for(int i=PROJECT;i<=LAYOUT;i++) if(shown[i]) {
        const Slot *slot=panelSlot[i];
        int y=slot->y-reclaim,h=slot->h;
        if(i==PROJECT) h+=shown[PROPERTIES]?upper:grow+uiMain_inspector.h+3+after-lower;
        if(i==PROPERTIES) { y+=upper-before; h+=grow-upper-lower+before+after; }
        if(i==LAYOUT) {
            if(!shown[PROJECT] && !shown[PROPERTIES]) { y=top; h=toolSlot->h+grow; }
            else { y+=grow-lower; h+=lower; }
        }
        place(pane[i],dx+slot->x,y,slot->w,h,1);
    }
    place(header,barSlot->x,barSlot->y,barSlot->w+dx,barSlot->h-reclaim,1);
    int extra=dx+code->x-left+(right?0:uiMainWidth-uiMain_explorer.x);
    extra-=arrange_extensions(right,left,top,toolSlot->h+grow);
    cw=max(1,code->w+extra);
    ch=max(1,code->h+grow+(showlog?0:out->y+out->h-code->y-code->h));
    place(canvas,left,top,cw,ch,1);
    const Slot *editor=&uiEditor_document;
    { int shift=nav_height(),narrow=uiEditor_gutter.w-gutter_width();
      place(app->source,left+editor->x-narrow,top+editor->y+shift,cw+editor->w-uiEditorWidth+narrow,ch+editor->h-uiEditorHeight-shift,view); }
    arrange_navigation();
    if (view && GetWindow(frame,GW_CHILD)!=app->source && !IsWindowVisible(completion)) SetWindowPos(app->source,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    if(finding) place_find(left,top);
    place(output,left+out->x-code->x,out->y+dy,out->w+extra,out->h,showlog);
    resize_fields(rootSpec,fullWidth,fullHeight);
    resize_fields(editorSpec,cw,ch);
    metrics(); redraw();
    if(placed && !resized) RedrawWindow(frame,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
}
static COLORREF blend(COLORREF a,COLORREF b,int p) {
    return RGB((GetRValue(a)*p+GetRValue(b)*(100-p))/100,
        (GetGValue(a)*p+GetGValue(b)*(100-p))/100,(GetBValue(a)*p+GetBValue(b)*(100-p))/100);
}
void ide_layout(UINT dpi,HFONT font,COLORREF fg,COLORREF bg,COLORREF field,COLORREF face,COLORREF accent) {
    HFONT old=bold;
    static DWORD previousSize;
    if (!optionsChanged && previousSize==options.editorSize && scale==dpi && ui==font && panel==bg && ink==fg && back==field && tile==face && blue==accent) {
        arrange(); return;
    }
    previousSize=options.editorSize; scale=dpi; optionsChanged=0;
    ui=font; ink=fg; panel=bg; back=field; tile=face; blue=accent; load_palette();
    for(int i=0;i<PANELS;i++) if(floating[i]) theme_window(pane[i]);
    measure_chrome();
    for(int i=-2;i<PANELS;i++) {
        const ExtSpec *e=i==-2?rootSpec:i==-1?editorSpec:paneSpec[i];
        HWND *handles=fieldHandles[e-builtExtensions];
        if(handles) for(int j=0;j<e->count;j++) SendMessageW(handles[j],WM_SETFONT,(WPARAM)ui,TRUE);
    }
    prepare_icons();
    muted=blend(ink,panel,74); line=blend(ink,panel,20);
    LOGFONTW lf; GetObjectW(ui,sizeof lf,&lf); lf.lfWeight=600;
    bold=CreateFontIndirectW(&lf);
    for (int j=0;j<PROPS;j++) {
        SendMessageW(labels[j],WM_SETFONT,(WPARAM)ui,TRUE);
        SendMessageW(prop[j],WM_SETFONT,(WPARAM)ui,TRUE); SendMessageW(prop[j],EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,0);
    }
    SendMessageW(sheetEdit,WM_SETFONT,(WPARAM)ui,TRUE);
    SendMessageW(heading,WM_SETFONT,(WPARAM)bold,TRUE);
    SendMessageW(hint,WM_SETFONT,(WPARAM)ui,TRUE);
    SendMessageW(findBox,WM_SETFONT,(WPARAM)ui,TRUE); SendMessageW(replaceBox,WM_SETFONT,(WPARAM)ui,TRUE);
    SendMessageW(output,WM_SETFONT,(WPARAM)ui,TRUE);
    SendMessageW(navObject,WM_SETFONT,(WPARAM)ui,TRUE); SendMessageW(navEvent,WM_SETFONT,(WPARAM)ui,TRUE);
    SendMessageW(completion,WM_SETFONT,(WPARAM)ui,TRUE);
    if (old) DeleteObject(old);
    static HFONT editorFont;
    HFONT next=CreateFontW(-dip(options.editorSize),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,options.face);
    if(next) {
        for(int i=0;i<3;i++) if(editors[i]) {
            SendMessageW(editors[i],WM_SETFONT,(WPARAM)next,FALSE);
            SendMessageW(editors[i],EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(dip(10),dip(10)));
        }
        DeleteObject(editorFont); editorFont=next; lastBacks=0;
    }
    arrange(); highlight();
}
static HWND make(PCWSTR cls,PCWSTR s,DWORD flags,int id) {
    /* An edit box created with a plain border draws it inside its text area. */
    int boxed=(flags&WS_BORDER) && !(flags&ES_MULTILINE) && !wcscmp(cls,L"EDIT");
    if(boxed) flags&=~WS_BORDER;
    return CreateWindowExW(boxed?WS_EX_CLIENTEDGE:0,cls,s,WS_CHILD|flags,0,0,1,1,frame,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
/* The generated runtime has created source and status. Attach the custom
   panes once, subclass the native editors, then apply DPI and preferences.
   Docking changes parents without recreating controls or losing focus state. */
void on_load(Main *m) {
    connect_extensions();
    pages=calloc(1,sizeof *pages);
    if (!pages) ExitProcess(ERROR_OUTOFMEMORY);
    app=m; frame=GetParent(m->source);
    scale=GetDpiForWindow(frame);
    WNDCLASSW cls={0};
    cls.style=CS_DBLCLKS; cls.lpfnWndProc=surface_proc;
    cls.hInstance=GetModuleHandleW(NULL); cls.lpszClassName=L"VisualCDesigner";
    RegisterClassW(&cls);
    canvas=make(cls.lpszClassName,L"Form designer",WS_CLIPSIBLINGS|WS_CLIPCHILDREN|WS_TABSTOP,500);
    heading=make(L"STATIC",L"",SS_CENTERIMAGE,501);
    hint=make(L"STATIC",L"",0,502);
    output=make(L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_HSCROLL,503);
    SendMessageW(output,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(dip(10),dip(10)));
    for (int i=0;i<PROPS;i++) {
        labels[i]=make(L"STATIC",propertyKey[i]->text,SS_CENTERIMAGE,510+i);
        prop[i]=make(i==7?L"BUTTON":L"EDIT",L"",WS_TABSTOP|(i==7?BS_OWNERDRAW:ES_AUTOHSCROLL),530+i);
        if (i!=7) SendMessageW(prop[i],EM_SETLIMITTEXT,219,0);
    }
    findBox=make(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL|WS_CLIPSIBLINGS,551);
    replaceBox=make(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL|WS_CLIPSIBLINGS,552);
    SendMessageW(findBox,EM_SETLIMITTEXT,200,0); SendMessageW(replaceBox,EM_SETLIMITTEXT,200,0);
    findFlags=make(L"STATIC",L"",SS_NOTIFY|WS_CLIPSIBLINGS,553); SetWindowSubclass(findFlags,flags_proc,1,0);
    SendMessageW(replaceBox,EM_SETCUEBANNER,TRUE,(LPARAM)L"Replace with");
    /* The runtime created the first editor. The other tabs match it. */
    editors[0]=m->source;
    for(int i=1;i<3;i++) editors[i]=make(L"RICHEDIT50W",L"",(DWORD)GetWindowLongPtrW(m->source,GWL_STYLE)&~(WS_CHILD|WS_VISIBLE),GetDlgCtrlID(m->source));
    oldOutput=(WNDPROC)SetWindowLongPtrW(output,GWLP_WNDPROC,(LONG_PTR)output_proc);
    completion=make(L"LISTBOX",L"Completions",WS_BORDER|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,550);
    for(int i=0;i<3;i++) {
        if(!editors[i]) ExitProcess(ERROR_OUTOFMEMORY);
        oldEditor=(WNDPROC)SetWindowLongPtrW(editors[i],GWLP_WNDPROC,(LONG_PTR)editor_proc);
        SendMessageW(editors[i],EM_SETEVENTMASK,0,ENM_CHANGE|ENM_SCROLL);
        SendMessageW(editors[i],EM_SETTEXTMODE,TM_RICHTEXT|TM_MULTILEVELUNDO,0);
        SendMessageW(editors[i],EM_SETLIMITTEXT,CAP-1,0);
    }
    create_navigation();
    create_shell();
    old_status=(WNDPROC)SetWindowLongPtrW(m->status,GWLP_WNDPROC,(LONG_PTR)status_proc);
    SetWindowTextW(output,L"Build output   •   Press F5 to compile and run.");
    swprintf_s(jobdir,128,L"build\\work%u",GetCurrentProcessId());
    static const Widget sample[]={
        {L"Label",L"heading",L"How many clicks?",L"x",L"-",48,40,352,32},
        {L"Label",L"total",L"0",L"x",L"-",48,88,352,48},
        {L"Button",L"reset",L"Reset",L"-",L"reset_click",72,184,144,44},
        {L"Button",L"add",L"Add one",L"-",L"add_click",232,184,144,44}
    };
    doc=(Design){.width=448,.height=288,.sel=3,.title=L"Click counter",.count=_countof(sample)};
    if(!reserve_controls(&doc,doc.count)) ExitProcess(ERROR_OUTOFMEMORY);
    memcpy(doc.controls,sample,sizeof sample);
    wcscpy(source[0],L"#include \"Main.ui.h\"\r\n\r\nvoid add_click(Main *form)\r\n{\r\n    ui_set_number(form->total, ++form->state.count);\r\n}\r\n\r\nvoid reset_click(Main *form)\r\n{\r\n    form->state.count = 0;\r\n    ui_set_number(form->total, 0);\r\n}\r\n");
    wcscpy(source[1],L"typedef struct {\r\n    unsigned count;\r\n} MainState;\r\n");
    SetWindowTextW(m->source,source[0]);
    reset_view(); m->state.loaded=1;
}

/* A line is checked as soon as the caret leaves it. */
static void caret_moved(void) {
    static int line=-1,checked=-1; if(!view) return;
    refresh_navigation(); tell_problem();
    if(navLine!=line && checked!=textVersion && options.leaveCheck && options.diagnostics && line>=0) { checked=textVersion; SetTimer(frame,47,30,NULL); }
    line=navLine;
}
static void auto_save(int tick) {
    static const int minutes[]={0,0,1,5,10}; static int passed; wchar_t which[MAX_PATH];
    if(tick && (options.autosave<2 || ++passed<minutes[options.autosave])) return;
    if(!options.autosave || hostFile>=0 || !*path || !dirty || drag || batch || job || !IsWindowEnabled(frame) || disk_changed(which)) return;
    passed=0; if(save_project(0)) note(L"Saved automatically");
}
static void reopen_last(void) {
    static wchar_t list[RECENTS][MAX_PATH];
    if(options.reopen && hostFile<0 && !dirty && !*path && recent_list(list) && GetFileAttributesW(list[0])!=INVALID_FILE_ATTRIBUTES) load_project(list[0]);
}
int ide_message(UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_TIMER && wp==61) { show_tip(); return 1; }
    if(msg==WM_TIMER && wp==62) { KillTimer(frame,62); caret_moved(); return 1; }
    if(msg==WM_TIMER && wp==63) { auto_save(1); return 1; }
    if(msg==WM_TIMER && wp==64) { KillTimer(frame,64); auto_save(0); return 1; }
    if(msg==WM_ACTIVATEAPP && !wp && options.autosave==1) SetTimer(frame,64,10,NULL);
    if(msg==WM_TIMER && wp==60) { KillTimer(frame,60); if(options.updates) check_updates(0); return 1; }
    if(msg==WM_TIMER && wp==48) { stop_overdue(); return 1; }
    if(msg==WM_TIMER && wp==49) { save_recovery(); return 1; }
    if(msg==WM_TIMER && wp==50) { KillTimer(frame,50); if(hostFile<0 && !dirty) offer_recovery(); reopen_last(); return 1; }
    if(msg==UPDATE_READY) { update_result((int)wp,(Update *)lp); return 1; }
    if (msg==SAFETY_READY) { safety_result((Safety *)lp); return 1; }
    if (msg==SEMANTIC_READY) { semantic_result((int)wp,(Analysis *)lp); return 1; }
    if (msg==WM_TIMER && wp==47) {
        KillTimer(frame,47);
        if(!view || debugging() || !options.diagnostics) return 1;
        if(job || analysisThread || IsWindowVisible(completion)) SetTimer(frame,47,300,NULL); else semantic_query(VC_IDLE);
        return 1;
    }
    if (msg==WM_TIMER && wp==46) { KillTimer(frame,46); unload_service(); return 1; }
    if (msg==DBG_NOTIFY) { debug_notice((int)wp,(HRESULT)lp); return 1; }
    if (msg==WM_TIMER && wp==44) { KillTimer(frame,44); highlight(); return 1; }
    if (msg==WM_TIMER && wp==45) { KillTimer(frame,45); complete(0); return 1; }
    if (msg==WM_CLOSE && debugging()) {
        debug_action(DBG_END); note(L"Stopping debugger. Close VisualC again when stopped."); return 1;
    }
    if (msg==WM_CLOSE && selectedProp>=0) commit(selectedProp);
    if (msg==WM_APP+15 || (msg==WM_TIMER && wp==42)) { poll_build(); if (!job) redraw(); return 1; }
    if (msg==WM_TIMER && wp==43) {
        int shown=show_mistake(); if(running()) return 1;
        KillTimer(frame,43); KillTimer(frame,48); redraw(); if(shown) return 1;
        DWORD code=0; wchar_t text[180];
        if(child) GetExitCodeProcess(child,&code);
        describe_exit(text,180,code);
        if(*fault_name(code)) wcscat_s(text,180,L"    •    Ctrl+F5 runs it in the debugger");
        note(text); return 1;
    }
    if (msg==WM_COMMAND && !loading) {
        if(rootSpec && lp && GetParent((HWND)lp)==frame && designer_notify(rootSpec,wp,lp)) return 1;
        if ((HWND)lp==completion && HIWORD(wp)==LBN_DBLCLK) { accept_completion(); return 1; }
        if ((HWND)lp==app->source && HIWORD(wp)==EN_VSCROLL && view) {
            damage_gutter();
            int top=(int)SendMessageW(app->source,EM_GETFIRSTVISIBLELINE,0,0);
            if(top<paintedFrom || top+ch/14>=paintedThrough) SetTimer(frame,44,USER_TIMER_MINIMUM,NULL);
            if(IsWindowVisible(completion)) { revision++; ShowWindow(completion,SW_HIDE); }
        }
        int i=LOWORD(wp)-530;
        if (i==7 && HIWORD(wp)==BN_CLICKED) { if(binds_action(current())) pick_command(); else open_event(); return 1; }
        if (i>=0 && i<PROPS && i!=7) {
            if (HIWORD(wp)==EN_SETFOCUS) { selectedProp=i; sheetAt=-1; describe_row(); RedrawWindow(pane[PROPERTIES],NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN); }
            if (HIWORD(wp)==EN_KILLFOCUS) { selectedProp=-1; commit(i); RedrawWindow(pane[PROPERTIES],NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN); }
            return 1;
        }
        if ((HWND)lp==app->source && HIWORD(wp)==EN_CHANGE && view) {
            referencePage=-1; textVersion++; shift_problems(); nav_soon(); damage_badge(); reveal_code(); needScan=1; regionCount=0; damage_gutter();
            revision++; if (!dirty) { dirty=1; title(); } SetTimer(frame,44,85,NULL); if(options.completion) SetTimer(frame,45,115,NULL); if(options.diagnostics) SetTimer(frame,47,600,NULL);
        }
    }
    return 0;
}
int ide_key(MSG *m) {
    if(lesson_key(m)) return 1;
    if(m->message==WM_MOUSELEAVE && m->hwnd==tipOwner) hide_tip();
    /* Arrow keys browse the open list. They never write code by themselves. */
    if(m->message==WM_KEYDOWN && (m->hwnd==navObject || m->hwnd==navEvent)) {
        int k=(int)m->wParam,open=(int)SendMessageW(m->hwnd,CB_GETDROPPEDSTATE,0,0);
        if(k==VK_ESCAPE && !open) { SetFocus(app->source); return 1; }
        if(!open && (k==VK_DOWN || k==VK_UP || k==VK_RETURN || k==VK_SPACE)) { SendMessageW(m->hwnd,CB_SHOWDROPDOWN,TRUE,0); return 1; }
        if(!open && (k==VK_PRIOR || k==VK_NEXT || k==VK_HOME || k==VK_END)) return 1;
        if(k!=VK_TAB && k<VK_F1) return 0;
    }
    if((m->message==WM_CHAR || m->message==WM_MOUSEWHEEL) && (m->hwnd==navObject || m->hwnd==navEvent) && !SendMessageW(m->hwnd,CB_GETDROPPEDSTATE,0,0)) return 1;
    if(finding && m->message==WM_LBUTTONDOWN && m->hwnd!=findBox && m->hwnd!=replaceBox && m->hwnd!=findFlags && !(replacing && m->hwnd==app->source)) close_find();
    if(view && m->message==WM_CHAR && m->wParam=='}' && m->hwnd==app->source && close_block()) return 1;
    if (m->message==WM_LBUTTONDOWN && m->hwnd!=completion) { revision++; ShowWindow(completion,SW_HIDE); }
    if (m->message==WM_SYSKEYDOWN && (m->lParam & (1L<<29))) {
        if (m->wParam==VK_RETURN) { command(PROJSET); return 1; }
        if(finding && (m->hwnd==findBox || m->hwnd==replaceBox) && m->wParam && wcschr(L"CWR",(wchar_t)m->wParam)) { flip_flag((int)(wcschr(L"CWR",(wchar_t)m->wParam)-L"CWR")); return 1; }
        PCWSTR keys=menuKeys; PCWSTR p=wcschr(keys,(wchar_t)m->wParam);
        if(p) { menu_open((int)(p-keys)); return 1; }
    }
    if(m->message==WM_LBUTTONDOWN || m->message==WM_KEYDOWN) hide_tip();
    /* The wheel belongs to the list even while one of its boxes has focus. */
    if(m->message==WM_MOUSEWHEEL && m->hwnd!=pane[PROPERTIES]) {
        POINT at={GET_X_LPARAM(m->lParam),GET_Y_LPARAM(m->lParam)}; HWND under=WindowFromPoint(at);
        if(under==pane[PROPERTIES] || IsChild(pane[PROPERTIES],under)) { SendMessageW(pane[PROPERTIES],WM_MOUSEWHEEL,m->wParam,m->lParam); return 1; }
    }
    if (m->message!=WM_KEYDOWN) return 0;
    int cell=sheet_key(m->hwnd,(int)m->wParam);
    if(cell) return cell>0;
    int ctrl=GetKeyState(VK_CONTROL)<0,shift=GetKeyState(VK_SHIFT)<0;
    int key=(int)m->wParam;
    /* A docked edit box owns navigation, Delete and clipboard shortcuts.
       Do not let these keystrokes reach the selected designer control. */
    if(GetDlgCtrlID(m->hwnd)>=FIELD_BASE) {
        HWND parent=GetParent(m->hwnd);
        for(int i=-2;i<PANELS;i++) if(parent==(i==-2?frame:i==-1?canvas:pane[i])) {
            int j=GetDlgCtrlID(m->hwnd)-FIELD_BASE;
            const ExtSpec *e=i==-2?rootSpec:i==-1?editorSpec:paneSpec[i];
            if(j>=e->count) break;
            int k=e->fields[j].tool;
            if(ctrl && key=='A' && (k==2 || k==7)) { SendMessageW(m->hwnd,EM_SETSEL,0,-1); return 1; }
            if(key!=VK_F5 && key!=VK_F7 && !(ctrl && key=='S')) return 0;
        }
    }
    if (selectedProp>=0) {
        if (key==VK_ESCAPE) { sync_props(); SetFocus(canvas); return 1; }
        if (key==VK_RETURN || key==VK_F5 || key==VK_F7 || (ctrl && key=='S')) {
            SetFocus(view?app->source:canvas); if (key==VK_RETURN) return 1;
        } else return 0;
    }
    if(ctrl && shift && key=='V') { command(SELFPROJECT); return 1; }
    if(ctrl && key==VK_OEM_COMMA) { command(OPTIONS); return 1; }
    if (ctrl && key=='F' && !shift) { quick_find(); return 1; }
    if (key==VK_F2 && !ctrl) { command(FUNCTIONS); return 1; }
    if (view && key==VK_F8) { command(NEXTERROR); return 1; }
    if (view && ctrl && key==VK_OEM_PERIOD) { command(FIXIT); return 1; }
    if (view && key==VK_F3) { find_next(shift); return 1; }
    if (finding && key==VK_ESCAPE) { close_find(); return 1; }
    if(ctrl && shift && key=='H') { command(FINDALL); return 1; }
    if (ctrl && (key=='H' || key=='G') && view) { command(key=='H'?REPLACETEXT:GOTOLINE); return 1; }
    if (replacing && key==VK_TAB && (m->hwnd==findBox || m->hwnd==replaceBox)) {
        HWND other=m->hwnd==findBox?replaceBox:findBox;
        SetFocus(other); SendMessageW(other,EM_SETSEL,0,-1); return 1;
    }
    if (m->hwnd==replaceBox) {
        if (key==VK_RETURN) { if(ctrl) replace_all(); else replace_next(); return 1; }
        if (ctrl && key=='A') { SendMessageW(replaceBox,EM_SETSEL,0,-1); return 1; }
        return 0;
    }
    if (m->hwnd==findBox) {
        if (key==VK_RETURN) { find_next(shift); return 1; }
        if (ctrl && key=='A') { SendMessageW(findBox,EM_SETSEL,0,-1); return 1; }
        return 0;
    }
    if (key==VK_ESCAPE) { revision++; KillTimer(frame,45); }
    if(view && m->hwnd==app->source && (key==VK_APPS || (key==VK_F10 && shift))) {
        SendMessageW(app->source,WM_CONTEXTMENU,(WPARAM)app->source,-1); return 1;
    }
    if (view && shift && key==VK_F12) { command(REFS); return 1; }
    if (view && ctrl && shift && key==VK_SPACE) { command(PARAMS); return 1; }
    if (key==VK_F12 || (ctrl && (key=='K' || (shift && key=='D')))) { semantic_query(key==VK_F12?VC_DEFINITION:key=='K'?VC_INFO:VC_CHECK); return 1; }
    if (view && m->hwnd==app->source && completion_key(key)) return 1;
    if (view && ctrl && shift && (key=='M' || key=='F' || key=='U')) {
        command(key=='M'?FOLD:key=='F'?CONTRACT:EXPAND); return 1;
    }
    if (ctrl && key==VK_SPACE) { command(COMPLETE); return 1; }
    if (ctrl && key=='M') { command(ADDFORM); return 1; }
    if (ctrl && (key==VK_PRIOR || key==VK_NEXT)) { command(key==VK_PRIOR?PREVFORM:NEXTFORM); return 1; }
    if (key==VK_F9 || key==VK_F10 || key==VK_F11) { command(key==VK_F9?MARK:key==VK_F10?STEP:INTO); return 1; }
    if (ctrl && (key==VK_F4 || key=='W')) { command(CLOSETAB); return 1; }
    if (ctrl && key==VK_F5) { command(DEBUGRUN); return 1; }
    if (ctrl && key=='S') { save_project(shift); return 1; }
    if (ctrl && key=='N') { command(NEW); return 1; }
    if (ctrl && key=='O') { open_click(app); return 1; }
    if (key==VK_F1) { if(shift) command(LESSONS); else if(ctrl) command(SHORTCUTS); else help_here(); return 1; }
    if(hostFile>=0 && view && key==VK_F4 && !ctrl) { command(PANE0+1); return 1; }
    if (key==VK_F4) { toggle_panel(PROPERTIES,1); scroll_rows(-list_rows()); SetFocus(prop[current()?0:1]); return 1; }
    if (ctrl && (key=='R' || key=='T')) { toggle_panel(key=='T'?TOOLS:PROJECT,1); return 1; }
    if (ctrl && key=='L') { command(OUTPUT); return 1; }
    if (ctrl && (key==VK_OEM_PLUS || key==VK_OEM_MINUS)) { command(key==VK_OEM_PLUS?ZOOMIN:ZOOMOUT); return 1; }
    if (!view && ctrl && (key=='X'||key=='C'||key=='V')) { command(key=='X'?CUT:key=='C'?COPY:PASTE); return 1; }
    if (key==VK_F5) { command(shift?STOP:RUN); return 1; }
    if(key==VK_F7) {
        if(hostFile>=0 && !view && !shift) host_handler();
        else if(hostFile>=0 && (view || shift)) host_open(lastDesign);
        else switch_view(shift||view?0:1);
        return 1;
    }
    if (key==VK_ESCAPE) { showlog=0; tool=-1; ReleaseCapture(); arrange(); return 1; }
    if (view) {
        if (ctrl && key=='A') { SendMessageW(app->source,EM_SETSEL,0,-1); return 1; }
        if (key==VK_RETURN && m->hwnd==app->source && !ctrl) { new_line(); return 1; }
        if (key==VK_TAB && m->hwnd==app->source && !ctrl && indent_lines(shift)) return 1;
        if (key==VK_TAB && m->hwnd==app->source) { SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)(&L"        "[8-options.spaces])); return 1; }
        return 0;
    }
    if (ctrl && key=='Z') { undo_click(app); return 1; }
    if (ctrl && key=='Y') { redo_click(app); return 1; }
    if (ctrl && key=='A') { command(SELECTALL); return 1; }
    if (ctrl && key==VK_RETURN) { command(MOREPROPS); return 1; }
    Widget *a=current();
    if (!a) return 0;
    if (ctrl && key=='D') { command(DUP); return 1; }
    if (key==VK_DELETE) { erase(); return 1; }
    if (key==VK_RETURN && m->hwnd==canvas) { open_event(); return 1; }
    if (key>=VK_LEFT && key<=VK_DOWN && m->hwnd==canvas) {
        int dx=((key==VK_RIGHT)-(key==VK_LEFT))*(ctrl?8:1);
        int dy=((key==VK_DOWN)-(key==VK_UP))*(ctrl?8:1);
        /* A run of key presses is one edit, like a single mouse drag. */
        static Design *burst; static ULONGLONG pressed;
        if(!nu || undo[nu-1]!=burst || nr || GetTickCount64()-pressed>900 || burst->sel!=doc.sel) { remember(); burst=nu?undo[nu-1]:NULL; }
        pressed=GetTickCount64();
        for(int i=0;i<doc.count;i++) if(picked(i)) {
            Widget *b=doc.controls+i;
            if(!shift) { dx=clamp(dx,-b->x,doc.width-b->w-b->x); dy=clamp(dy,-b->y,doc.height-b->h-b->y); }
        }
        for(int i=0;i<doc.count;i++) if(picked(i)) {
            Widget *b=doc.controls+i;
            if(shift) { b->w=clamp(b->w+dx,16,doc.width-b->x); b->h=clamp(b->h+dy,16,doc.height-b->y); }
            else { b->x+=dx; b->y+=dy; }
        }
        changed(); return 1;
    }
    return 0;
}
/* A clean exit needs neither its recovery copy nor its build folder. Keep
   the build while the application it contains is still running. */
void leave_workspace(void) {
    forget_recovery();
    if(!running() && !job) remove_tree(jobdir);
}
#include "test.inc"

