static void box(HDC dc,int x,int y,int w,int h,COLORREF color) {
    RECT r={dip(x),dip(y),dip(x+w),dip(y+h)};
    SetDCBrushColor(dc,color); FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void outline(HDC dc,int x,int y,int w,int h,COLORREF color) {
    RECT r={dip(x),dip(y),dip(x+w),dip(y+h)};
    SetDCBrushColor(dc,color); FrameRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void label(HDC dc,int x,int y,int w,int h,PCWSTR s,COLORREF color,int style) {
    RECT r={dip(x),dip(y),dip(x+w),dip(y+h)};
    SetTextColor(dc,color); SelectObject(dc,(style&2)?bold:ui);
    DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_NOPREFIX|DT_VCENTER|DT_END_ELLIPSIS|((style&1)?DT_CENTER:0));
}
/* Draw a control's text with its own font, colors and alignment. The font
   is scaled with the form so a large heading still fits at a low zoom. */
static COLORREF rgb_of(int value) { value--; return RGB(value>>16&255,value>>8&255,value&255); }
static COLORREF surface_color(void) { return hostFile<0 && doc.back?rgb_of(doc.back):panel; }
static COLORREF contrast(COLORREF c) { return GetRValue(c)*3+GetGValue(c)*6+GetBValue(c)>1400?RGB(26,34,48):RGB(240,244,250); }
static COLORREF back_color(const Widget *a,COLORREF usual) { return a->back?rgb_of(a->back):usual; }
static COLORREF text_color(const Widget *a) {
    COLORREF c=a->color?rgb_of(a->color):a->back?contrast(rgb_of(a->back)):doc.color && hostFile<0?rgb_of(doc.color):doc.back && hostFile<0?contrast(surface_color()):ink;
    return a->style&S_DISABLED?blend(c,surface_color(),50):c;
}
static HFONT widget_font(const Widget *a) {
    PCWSTR face=*a->face?a->face:hostFile<0 && *doc.face?doc.face:type_of(a->kind)==7?L"Consolas":L"Segoe UI";
    int size=a->font?a->font:hostFile<0 && doc.font?doc.font:16;
    return CreateFontW(-max(7,dip(z(size))),0,0,0,a->style&S_BOLD?FW_BOLD:FW_NORMAL,!!(a->style&16),!!(a->style&32),!!(a->style&64),
        DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,face);
}
static int text_width(HDC dc,const Widget *a,PCWSTR s) {
    HFONT f=widget_font(a); HGDIOBJ old=SelectObject(dc,f); SIZE size={0}; GetTextExtentPoint32W(dc,s,(int)wcslen(s),&size);
    SelectObject(dc,old); DeleteObject(f); return logical(size.cx)+2;
}
static void caption(HDC dc,const Widget *a,int x,int y,int w,int h,PCWSTR s,COLORREF color,int align,int multiline) {
    RECT r={dip(x),dip(y),dip(x+w),dip(y+h)};
    HFONT f=widget_font(a); HGDIOBJ old=SelectObject(dc,f);
    SetTextColor(dc,color);
    DrawTextW(dc,s,-1,&r,(multiline?DT_WORDBREAK:DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS)|(type_of(a->kind)?DT_NOPREFIX:0)|(align==2?DT_CENTER:align==3?DT_RIGHT:0));
    SelectObject(dc,old); DeleteObject(f);
}
/* Layout uses logical DIPs. Only the drawing primitives convert to physical
   pixels. Freeze zoom while resizing the form so the corner under the
   pointer does not move merely because the fit calculation changed. */
static void metrics(void) {
    if (drag==6) return;
    int available=cw;
    zoom=clamp(min((available-32)*100/doc.width,(ch-114)*100/doc.height),10,zoomMode);
    ox=(available-z(doc.width))/2;
    oy=82+max(0,(ch-116-z(doc.height))/5);
}
/* The strip holds the three files of the current form and every source file
   that was opened. Closing a tab only hides it. The file stays in the project
   and its text stays in memory, so nothing is lost. */
typedef struct { int view,extra,x,w; wchar_t text[64]; } Tab;
enum { TAB_HEIGHT=34, TAB_ROOM=24, FILES_WIDTH=84 };
static const Slot *tabSlot[]={&uiEditor_design,&uiEditor_code,&uiEditor_statefile};
static Tab tabs[3+256];
static int tabCount,filesX,hotClose=-1;
static int shown_view(void) { return hostFile>=0 && hostFile<3?hostFile:view; }
static void name_tab(Tab *t) {
    if(t->view==3) { wcscpy(t->text,extras[t->extra].name); return; }
    if(hostFile<0) {
        if(t->view) page_file(t->text,64,settings.kind,active,t->view); else swprintf_s(t->text,64,L"Form%d.form",active+1);
        return;
    }
    PCWSTR name=tabSlot[t->view]->text;
    if(!t->view && lastDesign) name=host_files[lastDesign]+4;
    if(t->view==1 && view && hostFile>2) name=wcsrchr(host_files[hostFile],L'\\')?wcsrchr(host_files[hostFile],L'\\')+1:host_files[hostFile];
    wcscpy_s(t->text,64,name);
}
static void arrange_tabs(void) {
    int now=shown_view(),room=cw-(hostFile<0?FILES_WIDTH:0);
    /* Whatever is on screen always has its tab. */
    if(now<3) closedTabs&=~(1<<now);
    else if(extraActive>=0) extras[extraActive].open=1;
    tabCount=0;
    for(int i=plain();i<3;i++) if(!(closedTabs>>i&1)) tabs[tabCount++]=(Tab){.view=i,.extra=-1,.w=tabSlot[i]->w};
    if(hostFile<0) for(int i=0;i<extraCount;i++) if(extras[i].open) tabs[tabCount++]=(Tab){.view=3,.extra=i,.w=tabSlot[1]->w};
    int width=0;
    for(int i=0;i<tabCount;i++) width+=tabs[i].w+1;
    int share=tabCount?room/tabCount-1:0;
    if(width>room) for(int i=0;i<tabCount;i++) tabs[i].w=clamp(share,72,tabs[i].w);
    /* Files that do not fit stay available under Files. Keep the one in use. */
    while(tabCount>1 && tabCount*73>room && share<72) {
        int drop=tabCount-1;
        if(tabs[drop].view==now && (now<3 || tabs[drop].extra==extraActive)) drop--;
        memmove(tabs+drop,tabs+drop+1,(tabCount-drop-1)*sizeof *tabs); tabCount--;
        share=room/tabCount-1;
    }
    int x=0;
    for(int i=0;i<tabCount;i++) { tabs[i].x=x; x+=tabs[i].w+1; name_tab(tabs+i); }
    filesX=x;
}
static int tab_at(int x,int y) {
    if(y<0 || y>=TAB_HEIGHT) return -1;
    for(int i=0;i<tabCount;i++) if(x>=tabs[i].x && x<tabs[i].x+tabs[i].w) return i;
    return -1;
}
static int close_at(int x,int y) {
    int i=tab_at(x,y);
    return tabCount>1 && i>=0 && x>=tabs[i].x+tabs[i].w-TAB_ROOM?i:-1;
}
static int tab_shown(const Tab *t) { return t->view==shown_view() && (t->view<3 || t->extra==extraActive); }
static void open_tab(const Tab *t) {
    if(t->view==3) open_extra(t->extra);
    else if(hostFile>=0 && !t->view) host_open(lastDesign);
    else if(hostFile>=0 && t->view==1 && view && hostFile>2) SetFocus(app->source);
    else switch_view(t->view);
}
static void close_tab(int i) {
    arrange_tabs();
    if(i<0 || i>=tabCount) return;
    if(tabCount<2) { note(L"The last tab stays open."); return; }
    Tab gone=tabs[i];
    if(tab_shown(&gone)) {
        Tab next=tabs[i+1<tabCount?i+1:i-1];
        open_tab(&next);
        if(tab_shown(&gone)) return; /* A save prompt was cancelled. */
    }
    if(gone.view==3) extras[gone.extra].open=0; else closedTabs|=1<<gone.view;
    hotClose=-1; redraw();
    wchar_t text[200]; swprintf_s(text,200,L"Closed %s    •    Open it again from %s",gone.text,gone.view==3?L"Files ▾":L"Project Explorer or the Window menu");
    note(text);
}
static void close_current_tab(void) {
    arrange_tabs();
    for(int i=0;i<tabCount;i++) if(tab_shown(tabs+i)) { close_tab(i); return; }
}
static int grid_label(void) { return cw-154>filesX+(hostFile<0?FILES_WIDTH:0); }
static int bandX,bandY,collapse; /* Selection box corner. Pending single selection. */
static void files_menu(void);
#include "preview.inc"
#include "start.inc"
static void render(HDC dc) {
    metrics();
    SetBkMode(dc,TRANSPARENT);
    if(closed) { draw_start(dc); return; }
    box(dc,0,0,cw,ch,back);
    box(dc,0,0,cw,35,blend(back,panel,70));
    arrange_tabs();
    for(int i=0;i<tabCount;i++) {
        const Tab *t=tabs+i;
        int selected=tab_shown(t),cross=tabCount>1?TAB_ROOM:0;
        box(dc,t->x,0,t->w,TAB_HEIGHT,selected?back:tile);
        if(selected) box(dc,t->x,0,t->w,2,blue);
        label(dc,t->x+6,1,t->w-6-cross,TAB_HEIGHT-1,t->text,selected?blue:ink,selected?3:1);
        if(!cross) continue;
        int cx=t->x+t->w-TAB_ROOM;
        if(hotClose==i) box(dc,cx+1,8,20,20,blend(RGB(216,59,72),selected?back:tile,80));
        label(dc,cx+1,7,20,20,L"×",hotClose==i?RGB(255,255,255):selected?ink:muted,1);
    }
    if(hostFile<0) {
        box(dc,filesX,0,FILES_WIDTH,TAB_HEIGHT,tile);
        label(dc,filesX,1,FILES_WIDTH,TAB_HEIGHT-1,L"Files  ▾",ink,1);
    } else if(cw>filesX+170) label(dc,filesX+12,0,cw-filesX-166,34,host_files[hostFile],muted,0);
    if (view) { paint_gutter(dc); paint_navigation(dc); return; }
    wchar_t buf[128];
    swprintf_s(buf,128,L"Grid %d    ·    %d%%",grid,zoom);
    if (grid_label()) label(dc,cw-150,0,145,38,buf,muted,1);
    int fw=z(doc.width),fh=z(doc.height);
    box(dc,ox+4,oy-30,fw,fh+36,line);
    box(dc,ox,oy-34,fw,34,tile);
    const Shown *face_=hostFile<0 && *doc.icon?shown_picture(doc.icon):NULL;
    if(face_) show_picture(dc,face_,1,ox+8,oy-27,20,20);
    label(dc,ox+(face_?36:12),oy-34,fw-(face_?74:50),34,doc.title,doc.nobar?muted:ink,2);
    label(dc,ox+fw-34,oy-34,34,34,L"×",doc.noclose?line:muted,1);
    box(dc,ox,oy,fw,fh,surface_color());
    outline(dc,ox-1,oy-35,fw+2,fh+36,doc.sel<0?blue:line);
    if (!current()) box(dc,ox+fw-3,oy+fh-3,8,8,blue);
    if (zoom>=60 && grid>1 && options.dots)
        for (int y=(int)options.gridSize;y<doc.height;y+=(int)options.gridSize)
            for (int x=(int)options.gridSize;x<doc.width;x+=(int)options.gridSize)
                SetPixelV(dc,dip(ox+z(x)),dip(oy+z(y)),line);
    order_items();
    for (int n=0;n<doc.count;n++) {
        int j=paintOrder[n]; Widget *a=&doc.controls[j];
        if(hostFile<0 && *a->holder && !on_page(j)) continue;
        int x=ox+z(a->x),y=oy+z(a->y),w=z(a->w),h=z(a->h),k=type_of(a->kind);
        /* Use the real atlas and command bindings in toolbar previews.
           A separator occupies a selectable rectangle even at low zoom. */
        if(command_surface()) {
            const struct CommandInfo *entry=command_info(a->binding);
            int row=design_kind()==EXT_COMMAND || wcsstr(host_files[hostFile],L"Menu.form")!=NULL;
            if(k==1 && design_kind()==EXT_COMMAND) label(dc,x,y,w,h,a->text,muted,0);
            else if(k==1) box(dc,row?x:x+w/2,row?y+h/2:y,row?w:1,row?1:h,line);
            else {
                box(dc,x,y,w,h,tile);
                if(entry && w>=20) flat(dc,x,y,min(32,w),h,entry->action.id,1);
                if(w>34) label(dc,x+32,y,w-32,h,*a->text?a->text:row && entry?entry->action.name:L"",ink,0);
            }
        } else if(!hostFile && (k==8 || k==7)) {
            box(dc,x,y,w,h,k==7?back:tile);
            outline(dc,x,y,w,h,line);
            label(dc,x,y,w,h,k==7?L"Designer / Code":a->text,ink,3);
        } else if(hostFile>=0 && k==10 && !wcscmp(a->name,L"logo") && wcsstr(path,L"About.form")) {
            HICON icon=(HICON)SendMessageW(frame,WM_GETICON,ICON_BIG,0);
            int size=min(w,h);
            if(icon) DrawIconEx(dc,dip(x+(w-size)/2),dip(y+(h-size)/2),icon,dip(size),dip(size),0,NULL,DI_NORMAL);
        } else if (k>=KT_TABS) { draw_preview(dc,a,k,x,y,w,h);
        } else if (k==17 || k==18) {
            int thick=a->pen?max(1,dip(z(a->pen))):1; COLORREF tone=a->color?rgb_of(a->color):doc.back && hostFile<0?contrast(surface_color()):ink,inside=a->back?rgb_of(a->back):NO_FILL;
            int l=dip(x),t=dip(y),r=dip(x+w),b=dip(y+h);
            if(k==18) {
                if(a->slope<2) { float m=thick/2.f; Spot p[2]={{l+m,a->slope?b-m:t+m},{r-m,a->slope?t+m:b-m}}; smooth_line(dc,p,2,(float)thick,tone,0); }
                else { RECT bar=a->slope==2?(RECT){l,(t+b)/2-thick/2,r,(t+b)/2-thick/2+thick}:(RECT){(l+r)/2-thick/2,t,(l+r)/2-thick/2+thick,b}; SetDCBrushColor(dc,tone); FillRect(dc,&bar,GetStockObject(DC_BRUSH)); }
            }
            else if (!_wcsicmp(a->text,L"Ellipse")) smooth_oval(dc,l,t,r-l,b-t,inside,tone,thick);
            else if (!_wcsicmp(a->text,L"Rounded")) smooth_round(dc,l,t,r-l,b-t,dip(z(20)),inside,tone,thick);
            else smooth_round(dc,l,t,r-l,b-t,0,inside,tone,thick);
        } else if (k==11 || k==12) {
            box(dc,x,y,w,h,tile); int top=a->high?a->high:100,v=clamp(MulDiv(_wtoi(a->text)-a->low,100,max(1,top-a->low)),0,100);
            if(k==11) box(dc,x+(w-12)*v/100,y,12,h,blue); else box(dc,x,y+(h-12)*v/100,w,12,blue);
        } else if (k==8) {
            outline(dc,x,y+9,w,h-9,muted); label(dc,x+10,y,w-16,22,a->text,ink,0);
        } else if (k>=9) {
            const Shown *p=hostFile<0 && (k==9 || k==10) && *a->text?shown_picture(a->text):NULL;
            box(dc,x,y,w,h,p?back_color(a,surface_color()):tile);
            if(p) show_picture(dc,p,a->fit,x,y,w,h);
            if(!p || k==9) outline(dc,x,y,w,h,line);
            if(!p) label(dc,x,y,w,h,*a->text?a->text:a->kind,ink,1);
        } else if (k==0 || k==1) {
            box(dc,x,y,w,h,back_color(a,k?surface_color():tile));
            if (!k || a->border==2) outline(dc,x,y,w,h,a->style&65536?blue:muted);
            if(hostFile>=0) label(dc,x,y,w,h,a->text,ink,hostFile>0 && k==1?0:1);
            else {
                const Shown *p=!k && *a->picture?shown_picture(a->picture):NULL; int left=x+(a->align==1 && !k?8:0);
                if(p) {
                    int high=clamp(z(p->h),4,max(4,h-z(10))),wide=max(4,MulDiv(high,p->w,p->h)),words=*a->text?text_width(dc,a,a->text):0,all=wide+(words?z(8)+words:0);
                    int at=a->align==1?left:a->align==3?x+w-8-all:x+(w-all)/2; at=max(at,x+4); show_picture(dc,p,1,at,y+(h-high)/2,wide,high);
                    caption(dc,a,at+wide+z(8),y,max(1,x+w-at-wide-z(8)),h,a->text,text_color(a),1,0);
                } else caption(dc,a,left,y,w-(a->align==3 && !k?8:0),h,a->text,text_color(a),a->align?a->align:2,k && (a->style&2048));
            }
        } else if (k==3 || k==4) {
            /* A real outline stays legible at every DPI, even when the
               selected UI font has a tiny ballot-box glyph. */
            int size=clamp(h-4,8,14),ty=y+(h-size)/2;
            if(a->back) box(dc,x,y,w,h,rgb_of(a->back));
            if(k==3) { box(dc,x+2,ty,size,size,back); outline(dc,x+2,ty,size,size,muted); if(a->style&4096) label(dc,x+1,ty-1,size+2,size+2,L"✓",blue,3); }
            else label(dc,x,y,20,h,a->style&4096?L"◉":L"○",a->style&4096?blue:text_color(a),1);
            caption(dc,a,x+21,y,w-21,h,a->text,text_color(a),1,0);
        } else {
            COLORREF text=a->back || a->color || (a->style&S_DISABLED)?text_color(a):ink;
            box(dc,x,y,w,h,back_color(a,back)); if(a->border!=1) outline(dc,x,y,w,h,line);
            if(k==5 && *a->cue && !a->pick) { caption(dc,a,x+6,y,w-30,h,a->cue,muted,1,0); label(dc,x+w-24,y,24,h,L"▾",ink,1); }
            else if (k==5 || k==6) {
                wchar_t list[220],*ctx;
                wcscpy(list,a->text);
                int yy=0,row=0;
                for (wchar_t *t=wcstok_s(list,L"|",&ctx);t && yy<h;t=wcstok_s(NULL,L"|",&ctx)) {
                    if(k==5 && ++row<a->pick) continue;
                    caption(dc,a,x+6,y+yy,w-24,min(h-yy,26),t,text,1,0);
                    if (k==5) break;
                    yy+=26;
                }
                if (k==5) label(dc,x+w-24,y,24,h,L"▾",ink,1);
            } else {
                wchar_t dots[220]; PCWSTR shown=*a->text?a->text:k==2?a->cue:L"";
                if(k==2 && (a->style&256) && *a->text) { size_t length=wcslen(a->text); wmemset(dots,L'●',length); dots[length]=0; shown=dots; }
                caption(dc,a,x+6,y+(k==7?4:0),w-12,k==7?h-8:h,shown,*a->text?text:muted,a->align,k==7);
            }
        }
    }
    Widget *a=current();
    int several=picks();
    for(int i=0;several>1 && i<doc.count;i++) if(picked(i) && i!=doc.sel) {
        const Widget *b=doc.controls+i;
        outline(dc,ox+z(b->x)-3,oy+z(b->y)-3,z(b->w)+6,z(b->h)+6,blue);
    }
    if (a) {
        int x=ox+z(a->x),y=oy+z(a->y),w=z(a->w),h=z(a->h);
        outline(dc,x-3,y-3,w+6,h+6,blue);
        for (int j=0;j<4;j++) box(dc,x+(j&1?w+3:-3)-3,y+(j&2?h+3:-3)-3,7,7,blue);
        swprintf_s(buf,128,L"%s    ·    %d, %d    ·    %d × %d",a->name,a->x,a->y,a->w,a->h);
        if(several>1) swprintf_s(buf,128,L"%d controls    ·    %s leads    ·    Format menu aligns to it",several,a->name);
    } else swprintf_s(buf,128,L"Main    ·    %d × %d    ·    %d controls",doc.width,doc.height,doc.count);
    if(drag==7) {
        int x=ox+z(min(sx,bandX)),y=oy+z(min(sy,bandY));
        outline(dc,x,y,max(1,z(abs(bandX-sx))),max(1,z(abs(bandY-sy))),blue);
    }
    label(dc,0,ch-32,cw,32,buf,muted,1);
    if (tool>=0 && mx>=ox && my>=oy) outline(dc,mx,my,z(tools[tool].w),z(tools[tool].h),blue);
}
/* Paint order is back to front. Hit testing walks the same order in
   reverse so an overlapping click selects the visible control. */
static int hit(int x,int y) {
    order_items();
    for (int n=doc.count-1;n>=0;n--) {
        int j=paintOrder[n]; Widget *a=&doc.controls[j];
        if(hostFile<0 && *a->holder && !on_page(j)) continue;
        if (x>=a->x && x<a->x+a->w && y>=a->y && y<a->y+a->h) return j;
    }
    return -1;
}
static int handle(int x,int y) {
    Widget *a=current();
    if (!a) return abs(x-ox-z(doc.width))<=7 && abs(y-oy-z(doc.height))<=7?6:0;
    for (int j=0;j<4;j++)
        if (abs(x-ox-z(a->x)-(j&1?z(a->w)+3:-3))<=6 &&
            abs(y-oy-z(a->y)-(j&2?z(a->h)+3:-3))<=6) return 2+j;
    return 0;
}
/* Derive each move from the mouse-down snapshot, never the previous
   snapped position. This prevents rounding drift at fractional zoom.
   Drag 1 moves, 2..5 encode the corner, and 6 resizes the form. */
static void move_item(int x,int y) {
    if (drag==6) {
        int minw=120,minh=100;
        for(int i=0;i<doc.count;i++) {
            Widget *item=&doc.controls[i];
            minw=max(minw,item->x+item->w); minh=max(minh,item->y+item->h);
        }
        doc.width=clamp(snap(x),minw,2400); doc.height=clamp(snap(y),minh,1600); InvalidateRect(canvas,NULL,FALSE); return;
    }
    Widget *a=current(),*b=&before.controls[before.sel];
    Widget previous=*a;
    if (drag==1) {
        /* Limit the shared distance, so the group keeps its shape at an edge. */
        int dx=snap(b->x+x-sx)-b->x,dy=snap(b->y+y-sy)-b->y,group=0;
        for(int i=0;i<doc.count;i++) if(picked(i)) {
            const Widget *o=before.controls+i;
            dx=clamp(dx,-o->x,doc.width-o->w-o->x); dy=clamp(dy,-o->y,doc.height-o->h-o->y); group++;
        }
        for(int i=0;i<doc.count;i++) if(picked(i)) {
            doc.controls[i].x=before.controls[i].x+dx; doc.controls[i].y=before.controls[i].y+dy;
        }
        if(type_of(a->kind)==KT_TABS) { follow_tabs(); InvalidateRect(canvas,NULL,FALSE); return; }
        if(group>1) { follow_tabs(); if(previous.x!=a->x || previous.y!=a->y) InvalidateRect(canvas,NULL,FALSE); return; }
    } else {
        int right=b->x+b->w,bottom=b->y+b->h;
        if ((drag-2)&1) right=clamp(snap(right+x-sx),b->x+16,doc.width);
        else a->x=clamp(snap(b->x+x-sx),0,right-16);
        if ((drag-2)&2) bottom=clamp(snap(bottom+y-sy),b->y+16,doc.height);
        else a->y=clamp(snap(b->y+y-sy),0,bottom-16);
        a->w=right-a->x; a->h=bottom-a->y;
        a->lastX=a->x; a->lastY=a->y; /* The page keeps its controls in place. */
    }
    if (previous.x==a->x && previous.y==a->y && previous.w==a->w && previous.h==a->h) return;
    /* Invalidate only the previous and next selection rectangles plus the
       coordinate readout. The margin covers the handles and selection border. */
    RECT old={dip(ox+z(previous.x)-9),dip(oy+z(previous.y)-9),dip(ox+z(previous.x+previous.w)+9),dip(oy+z(previous.y+previous.h)+9)};
    RECT next={dip(ox+z(a->x)-9),dip(oy+z(a->y)-9),dip(ox+z(a->x+a->w)+9),dip(oy+z(a->y+a->h)+9)};
    RECT info={0,dip(ch-33),dip(cw),dip(ch)};
    InvalidateRect(canvas,&old,FALSE); InvalidateRect(canvas,&next,FALSE); InvalidateRect(canvas,&info,FALSE);
}
static void area_click(int,int);
/* The start page stands in for the designer while no project is open. */
static int start_message(UINT msg,int x,int y) {
    switch(msg) {
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_MBUTTONUP: return 1;
    case WM_LBUTTONUP: start_click(x,y); return 1;
    case WM_RBUTTONUP: area_click(x,y); return 1;
    case WM_MOUSEMOVE: start_hover(x,y); return 1;
    case WM_MOUSELEAVE: if(startHot>=0) { startHot=-1; InvalidateRect(canvas,NULL,FALSE); } return 1;
    }
    return 0;
}
static LRESULT CALLBACK surface_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
    int fx=unzoom(x-ox),fy=unzoom(y-oy);
    int k=-1;
    int inside=fx>=0 && fy>=0 && fx<doc.width && fy<doc.height;
    if(closed && start_message(msg,x,y)) return 0;
    switch (msg) {
    case WM_COMMAND:
        if(lp && ((HWND)lp==navObject || (HWND)lp==navEvent)) { if(HIWORD(wp)==CBN_SELENDOK) PostMessageW(w,WM_APP+71,(HWND)lp==navEvent,0); return 0; }
        return designer_notify(editorSpec,wp,lp);
    case WM_APP+71: choose_navigation((int)wp); return 0;
    case WM_DRAWITEM: if(wp==570 || wp==571) { draw_navigation((const DRAWITEMSTRUCT *)lp); return TRUE; } /* fall through */
    case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORBTN:
        return SendMessageW(frame,msg,wp,lp);
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(w,&ps);
        RECT r; GetClientRect(w,&r);
        static HDC dc;
        static HBITMAP buffer;
        static int bw,bh;
        int h=r.bottom;
        if (!dc) dc=CreateCompatibleDC(target);
        if (!buffer || bw<r.right || bh<h) {
            HBITMAP next=CreateCompatibleBitmap(target,r.right,h);
            if (next) {
                SelectObject(dc,next);
                if (buffer) DeleteObject(buffer);
                buffer=next; bw=r.right; bh=h;
            }
        }
        int saved=SaveDC(dc);
        IntersectClipRect(dc,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right,ps.rcPaint.bottom);
        render(dc);
        RestoreDC(dc,saved);
        BitBlt(target,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right-ps.rcPaint.left,ps.rcPaint.bottom-ps.rcPaint.top,dc,ps.rcPaint.left,ps.rcPaint.top,SRCCOPY);
        EndPaint(w,&ps); return 0;
    }
    case WM_RBUTTONUP:
        if(!view && y>=TAB_HEIGHT) { int at=hit(fx,fy); if(at>=0 && picked(at)) lead_item(at); else select_item(at); }
        area_click(x,y); return 0;
    case WM_MBUTTONDOWN: return 0;
    case WM_MBUTTONUP: if(tab_at(x,y)>=0) close_tab(tab_at(x,y)); return 0;
    case WM_MOUSELEAVE:
        hide_tip();
        if(hotClose>=0) { hotClose=-1; redraw(); }
        return 0;
    case WM_LBUTTONDBLCLK:
        if(y<TAB_HEIGHT) return SendMessageW(w,WM_LBUTTONDOWN,wp,lp);
        if (k>=0) { tool=-1; add(k,16+doc.count*8,16+doc.count*8,NULL); }
        else if (hit(fx,fy)>=0) { select_item(hit(fx,fy)); if(!host_drill()) open_event(); }
        else if(hostFile<0 && !view && inside && y>38) { select_item(-1); open_event(); }
        return 0;
    case WM_LBUTTONDOWN:
        arrange_tabs();
        if(close_at(x,y)>=0) { close_tab(close_at(x,y)); return 0; }
        SetFocus(w);
        if(tab_at(x,y)>=0) { Tab t=tabs[tab_at(x,y)]; open_tab(&t); return 0; }
        if(hostFile<0 && x>=filesX && x<filesX+FILES_WIDTH && y<TAB_HEIGHT) { files_menu(); return 0; }
        if (k>=0) { tool=k; SetCapture(w); redraw(); return 0; }
        if (view) { if(in_badge(x,y)) command(CHECKC); else if (y>=uiEditor_gutter.y+nav_height() && x<uiEditor_gutter.x+uiEditor_gutter.w) click_gutter(x,y); return 0; }
        if (tool>=0 && inside) { add(tool,fx,fy,NULL); tool=-1; return 0; }
        tool=-1;
        if (grid_label() && x>cw-150 && y<38) { grid=grid>1?1:(int)options.gridSize; redraw(); return 0; }
        drag=handle(x,y);
        collapse=0;
        if (!drag) {
            int at=hit(fx,fy),extend=(wp&(MK_CONTROL|MK_SHIFT))!=0;
            if(at>=0 && extend) { toggle_item(at); return 0; }
            if(at>=0) {
                if(picked(at) && picks()>1) { lead_item(at); collapse=1; } else select_item(at);
                if(hostFile<0 && header_at(at,fx,fy)) { doc.controls[at].turned=header_at(at,fx,fy); note(L"Controls you drop now belong to this page."); }
                drag=1;
            } else if(y>38) {
                if(!extend) select_item(-1);
                drag=7; bandX=fx; bandY=fy;
            }
        }
        if (drag) { sx=fx; sy=fy; if(copy_design(&before,&doc)) SetCapture(w); else drag=0; }
        return 0;
    case WM_MOUSEMOVE:
        if(!drag && tool<0) {
            int over=tab_at(x,y);
            if(close_at(x,y)>=0) hover_tip(w,L"Close this tab. The file stays in the project.",700);
            else if(over>=0) hover_tip(w,tabs[over].view==0?L"The form as you design it. Shift+F7":tabs[over].view==1?L"The C code that runs when something happens on the form. F7":tabs[over].view==2?L"The variables that belong to this form. Reach them through form->state.":L"An additional source file of the project. Middle-click closes the tab.",701+over);
            else if(hostFile<0 && y<TAB_HEIGHT && x>=filesX && x<filesX+FILES_WIDTH) hover_tip(w,L"Add, open and remove source files.",720);
            else if(in_badge(x,y)) hover_tip(w,L"Click to list all problems. F8 goes to the next one.",721);
            else hover_tip(w,NULL,-2);
        }
        if(!drag && tool<0 && close_at(x,y)!=hotClose) {
            TRACKMOUSEEVENT track={sizeof track,TME_LEAVE,w,0}; TrackMouseEvent(&track);
            hotClose=close_at(x,y);
            RECT strip={0,0,dip(cw),dip(TAB_HEIGHT)}; InvalidateRect(w,&strip,FALSE);
        }
        if (tool>=0) {
            SetCursor(LoadCursorW(NULL,IDC_CROSS));
            if (mx==x && my==y) return 0;
            for (int i=0;i<2;i++) {
                RECT r={dip(mx-2),dip(my-2),dip(mx+z(tools[tool].w)+2),dip(my+z(tools[tool].h)+2)};
                if (mx>=ox && my>=oy) InvalidateRect(canvas,&r,FALSE);
                mx=x; my=y;
            }
        }
        else if (drag==7) { bandX=fx; bandY=fy; InvalidateRect(canvas,NULL,FALSE); }
        else if (drag) move_item(fx,fy);
        else {
            int h=handle(x,y);
            SetCursor(LoadCursorW(NULL,h?(h==2||h==5?IDC_SIZENWSE:IDC_SIZENESW):
                tab_at(x,y)>=0?IDC_ARROW:hit(fx,fy)>=0?IDC_SIZEALL:IDC_ARROW));
        }
        return 0;
    case WM_LBUTTONUP:
        if (tool>=0 && inside) { add(tool,fx,fy,NULL); tool=-1; }
        else if (tool>=0 && k<0) tool=-1;
        if(drag==7) {
            int l=min(sx,fx),t=min(sy,fy),r=max(sx,fx),b=max(sy,fy),last=-1;
            if(r-l>2 || b-t>2) for(int i=0;i<doc.count;i++) {
                Widget *a=doc.controls+i;
                if(on_page(i) && a->x<r && a->x+a->w>l && a->y<b && a->y+a->h>t) { a->picked=1; last=i; }
            }
            drag=0;
            if(last>=0) { if(doc.sel<0) doc.sel=last; sync_props(); }
        }
        if(drag==1 && collapse && same_design(&before,&doc)) select_item(doc.sel);
        else if (drag && !same_design(&before,&doc)) { push(undo,&nu,&before); clear_stack(redo,&nr); changed(); }
        drag=0; metrics(); ReleaseCapture(); redraw(); return 0;
    case WM_CAPTURECHANGED:
        if(drag==7) { drag=0; redraw(); }
        else if (drag) { move_design(&doc,&before); drag=0; redraw(); }
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
