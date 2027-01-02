/* Flat artwork in 24-unit coordinates. Red and green store coverage for two inks.
   Rasterize once per monitor scale/palette, then alpha-blit from one small atlas. */
#pragma comment(lib,"msimg32.lib")
static HDC atlas;
static HBITMAP sprites;
static int iconSize;
static COLORREF iconPanel,iconInk;
enum { PIN_ICON=96, FLOAT_ICON, ICONS=LAST_COMMAND };
static int artless; /* The last command had no picture of its own. */
static void art(HDC dc,int id) {
    COLORREF b=RGB(255,0,0),m=RGB(0,255,0),clear=0;
#define F(c) SetDCBrushColor(dc,c)
#define R(c,x,y,w,h) do { F(c); Rectangle(dc,x,y,(x)+(w),(y)+(h)); } while(0)
#define O(c,x,y,w,h) do { F(c); Ellipse(dc,x,y,(x)+(w),(y)+(h)); } while(0)
#define P(c,...) do { POINT pts[]={__VA_ARGS__}; F(c); Polygon(dc,pts,(int)_countof(pts)); } while(0)
#define B(x,y,w,h) do { R(b,x,y,w,h); R(clear,(x)+2,(y)+2,(w)-4,(h)-4); } while(0)
#define PLUS(x,y) do { R(m,(x)-4,(y)-1,8,2); R(m,(x)-1,(y)-4,2,8); } while(0)
    switch(id) {
    case NEWPANE: case NEWMENU: case NEWBAR: case NEWCOMMAND: case NEW: R(b,4,2,13,19); R(clear,6,4,9,15); R(clear,10,11,10,11); PLUS(16,17); break;
    case LESSONS: P(b,{12,3},{23,8},{12,13},{1,8}); P(m,{5,12},{12,15},{19,12},{19,17},{12,20},{5,17}); R(b,21,9,2,8); break;
    case OPEN: case PANE0+1: case 75:
        P(b,{2,4},{10,4},{12,6},{21,6},{21,19},{2,19});
        P(m,{5,9},{23,9},{20,20},{2,20}); break;
    case SAVE: P(b,{3,3},{17,3},{21,7},{21,21},{3,21}); R(clear,7,3,8,6); R(clear,6,12,12,9); R(m,8,14,8,5); break;
    case CUT: P(b,{4,2},{7,3},{17,16},{15,17}); P(b,{20,2},{17,3},{7,16},{9,17});
        for(int x=3;x<15;x+=10) { O(m,x,14,8,8); O(clear,x+2,16,4,4); } break;
    case COPY: case FLOAT_ICON: R(m,2,2,13,15); R(clear,6,6,15,15); B(8,8,13,14); break;
    case PASTE: B(4,4,16,18); R(m,8,2,8,5); R(b,8,10,8,2); R(b,8,14,6,2); break;
    case REDO: case UNDO: {
        int f=id==REDO?-1:1;
#define X(x) (12+f*((x)-12))
        P(b,{X(2),9},{X(10),2},{X(10),7},{X(16),7},{X(21),11},{X(21),17},{X(17),21},{X(10),21},{X(10),18},{X(16),18},{X(18),16},{X(18),12},{X(15),10},{X(10),10},{X(10),16});
#undef X
        break;
    }
    case MARK: O(b,4,4,16,16); break;
    case PAUSEAPP: R(b,5,4,5,16); R(b,14,4,5,16); break;
    case STEP: P(b,{2,12},{2,8},{7,3},{15,3},{19,7},{22,4},{22,13},{13,13},{17,9},{14,6},{8,6}); O(m,9,15,6,6); break;
    case INTO: P(b,{10,2},{14,2},{14,9},{19,9},{12,16},{5,9},{10,9}); R(m,4,19,16,3); break;
    case QUICKFIND: case REFS: O(b,2,2,16,16); O(clear,5,5,10,10); P(m,{13,16},{16,13},{23,20},{20,23});
        if(id==REFS) O(m,8,8,4,4); break;
    case GOTODEF: R(m,3,11,12,3); P(b,{12,5},{21,13},{12,20}); break;
    case PROJSET: R(m,2,3,20,4); R(b,2,10,20,3); R(b,2,17,20,3); R(m,14,8,4,7); R(m,6,15,4,7); break;
    case RUN: P(m,{5,2},{22,12},{5,22}); break;
    case STOP: R(b,4,4,16,16); break;
    case DESIGN: case 68: B(2,4,20,16); R(b,3,6,17,2); R(m,6,11,5,6); R(m,13,11,5,3); break;
    case CODE: case 81:
        P(b,{8,5},{1,12},{8,19},{10,17},{5,12},{10,7});
        P(b,{16,5},{23,12},{16,19},{14,17},{19,12},{14,7});
        if(id==81) R(m,10,10,4,4); else P(m,{13,3},{16,3},{11,21},{8,21}); break;
    case PANE0: R(b,2,7,20,14); B(8,3,8,7); R(clear,2,12,20,2); R(m,10,11,4,5); break;
    case PANE0+2: case FORM: for(int i=0;i<3;i++){ R(b,2,5+i*6,20,2); O(m,i==1?13:5,3+i*6,6,6); } break;
    case PANE0+3: B(2,3,20,15); R(m,5,6,9,7); R(b,10,17,4,3); R(b,6,20,12,2); break;
    case OUTPUT: B(1,4,22,16); P(m,{5,7},{10,12},{5,17},{4,15},{7,12},{4,9}); R(b,12,14,7,2); break;
    case THEME: O(b,2,2,20,20); O(clear,5,5,14,14); P(m,{12,2},{18,4},{22,11},{20,18},{12,22}); break;
    case GRID: for(int y=3;y<22;y+=8) for(int x=3;x<22;x+=8) R(x==11?m:b,x,y,3,3); break;
    case CENTERX: R(b,11,2,2,20); R(m,3,5,18,5); R(m,6,14,12,5); break;
    case CENTERY: R(b,2,11,20,2); R(m,5,3,5,18); R(m,14,6,5,12); break;
    case ALIGNLEFT: R(b,2,2,2,20); R(m,6,5,15,5); R(m,6,14,9,5); break;
    case ALIGNRIGHT: R(b,20,2,2,20); R(m,3,5,15,5); R(m,9,14,9,5); break;
    case ALIGNTOP: R(b,2,2,20,2); R(m,5,6,5,15); R(m,14,6,5,9); break;
    case ALIGNBOTTOM: R(b,2,20,20,2); R(m,5,3,5,15); R(m,14,9,5,9); break;
    case SPREADX: R(b,2,4,4,16); R(m,10,7,4,10); R(b,18,4,4,16); break;
    case SPREADY: R(b,4,2,16,4); R(m,7,10,10,4); R(b,4,18,16,4); break;
    case FRONT: case BACK: R(id==FRONT?m:b,2,2,13,13); R(clear,8,8,14,14); R(id==FRONT?b:m,10,10,12,12); break;
    case ZOOMIN: case ZOOMOUT: O(b,2,2,16,16); O(clear,4,4,12,12); P(b,{13,16},{16,13},{23,20},{20,23}); R(m,6,9,8,2); if(id==ZOOMIN) R(m,9,6,2,8); break;
    case PIN_ICON: R(b,5,3,14,3); R(b,7,6,10,6); R(b,4,12,16,3); R(m,11,15,2,7); break;
    case 60: B(1,5,22,14); R(m,6,11,12,2); break;
    case 61: P(b,{2,21},{10,3},{14,3},{22,21},{18,21},{12,7},{6,21}); R(m,7,14,10,3); break;
    case 62: B(1,5,22,14); R(m,7,3,2,18); R(m,5,2,6,2); R(m,5,20,6,2); break;
    case 63: B(3,3,18,18); P(m,{6,12},{8,10},{11,13},{17,6},{19,8},{11,17}); break;
    case 64: O(b,2,2,20,20); O(clear,5,5,14,14); O(m,8,8,8,8); break;
    case 65: B(1,5,22,14); R(b,5,11,6,2); P(m,{12,10},{20,10},{16,15}); break;
    case 66: case 67: case 76:
        if(id!=76) B(2,3,20,18);
        for(int i=0;i<3;i++) { R(i==1?m:b,id==66?10:6,7+i*4,i==2?6:9,2); if(id==66) R(m,6,7+i*4,2,2); }
        if(id==76) R(b,2,5,2,14); break;
    case 69: case 70: if(id==69) B(1,3,22,18);
        O(m,5,6,5,5); P(b,{3,18},{9,12},{12,15},{16,9},{21,18}); break;
    case 71: B(1,7,22,10); R(m,5,9,7,6); break;
    case 72: B(7,1,10,22); R(m,9,5,6,7); break;
    case 73: O(b,2,2,20,20); O(clear,4,4,16,16); R(m,11,6,2,7); R(m,11,11,6,2); break;
    case 74: P(b,{2,13},{6,5},{18,5},{22,13}); R(b,2,14,20,5); R(m,15,15,5,3); break;
    case 77: R(b,2,3,13,13); O(m,8,8,14,14); break;
    case 78: P(b,{3,19},{19,3},{21,5},{5,21}); O(m,1,17,6,6); O(m,17,1,6,6); break;
    case 79: R(b,4,6,16,12); O(b,4,14,16,8); O(m,4,2,16,8); R(clear,4,12,16,2); break;
    /* Commands that previously only appeared in text menus can now be
       placed on either strip. Give them a visible generic command glyph. */
    default: artless=1; B(3,4,18,16); R(m,6,8,12,2); R(m,6,13,8,2); break;
    case 82: R(b,2,8,20,14); R(clear,4,10,16,10); R(b,2,3,8,6); R(m,12,4,8,3); break;
    case 83: B(1,7,22,10); R(m,4,10,10,4); break;
    case 84: R(b,1,11,22,2); O(m,9,7,10,10); break;
    case 85: B(1,5,22,14); R(b,15,5,2,14); P(m,{17,10},{21,10},{19,7}); P(m,{17,13},{21,13},{19,16}); R(m,6,9,2,6); break;
    case 86: B(2,4,20,18); R(b,2,4,20,5); R(m,6,2,2,4); R(m,16,2,2,4); R(m,13,14,5,5); break;
    case 87: B(2,3,20,19); R(b,2,3,20,5); for(int y=10;y<20;y+=4) for(int x=5;x<19;x+=5) R(x==10 && y==14?m:b,x,y,3,2); break;
    case 88: B(1,3,22,18); R(b,1,3,22,5); R(b,9,3,2,18); R(m,13,11,7,2); R(m,13,15,7,2); R(b,4,11,4,2); R(b,4,15,4,2); break;
    case 89: R(b,2,2,8,5); R(b,5,7,2,13); R(b,7,11,4,2); R(b,7,18,4,2); R(m,11,9,10,6); R(m,11,16,10,6); break;
    case 90: B(2,2,20,20); R(m,6,6,6,6); R(b,14,7,5,2); R(b,14,10,5,2); R(b,6,14,13,2); R(b,6,17,9,2); break;
    case 91: O(b,1,8,12,9); O(clear,3,10,8,5); O(m,11,8,12,9); O(clear,13,10,8,5); R(b,8,12,8,2); break;
    case 92: B(1,3,22,18); R(m,3,15,12,4); R(b,16,15,5,4); break;
    case 80: B(2,2,13,13); B(9,9,13,13); R(m,10,10,4,4); break;
    }
#undef PLUS
#undef B
#undef P
#undef O
#undef R
#undef F
}
static int generic_icon(int id) { artless=0; art(NULL,id); return artless; }
static void prepare_icons(void) {
    int n=dip(21),s=n*4;
    if (sprites && iconSize==n && iconPanel==panel && iconInk==ink) return;
    if (!atlas) atlas=CreateCompatibleDC(NULL);
    HDC tmp=CreateCompatibleDC(NULL);
    BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),s,-s,1,32,BI_RGB};
    DWORD *raw,*dst;
    HBITMAP scratch=CreateDIBSection(tmp,&bi,DIB_RGB_COLORS,(void **)&raw,NULL,0);
    bi.bmiHeader.biWidth=n*ICONS; bi.bmiHeader.biHeight=-2*n;
    HBITMAP next=CreateDIBSection(atlas,&bi,DIB_RGB_COLORS,(void **)&dst,NULL,0);
    if (!tmp || !atlas || !scratch || !next) { DeleteDC(tmp); DeleteObject(scratch); DeleteObject(next); return; }
    SelectObject(tmp,scratch); SelectObject(tmp,GetStockObject(NULL_PEN)); SelectObject(tmp,GetStockObject(DC_BRUSH));
    SetMapMode(tmp,MM_ANISOTROPIC); SetWindowExtEx(tmp,24,24,NULL); SetViewportExtEx(tmp,s,s,NULL);
    int dark=GetRValue(panel)<128;
    COLORREF primary=dark?RGB(83,163,255):RGB(27,105,219),mint=dark?RGB(40,217,173):RGB(0,140,113);
    if (blue==ink) primary=mint=ink;
    for(int id=1;id<ICONS;id++) {
        PatBlt(tmp,0,0,24,24,BLACKNESS); art(tmp,id); GdiFlush();
        COLORREF c=(id==STOP || id==MARK)?RGB(238,81,92):primary;
        for(int y=0;y<n;y++) for(int x=0;x<n;x++) {
            int a=0,b=0;
            for(int j=0;j<4;j++) for(int i=0;i<4;i++) {
                DWORD p=raw[(4*y+j)*s+4*x+i]; a+=(p>>16)&255; b+=(p>>8)&255;
            }
            int alpha=(a+b+8)/16;
            DWORD *pixel=dst+(y*ICONS+id)*n+x;
#define CHANNEL(get) ((get(c)*a+get(mint)*b+2040)/4080)
            *pixel=((DWORD)alpha<<24)|RGB(CHANNEL(GetBValue),CHANNEL(GetGValue),CHANNEL(GetRValue));
#undef CHANNEL
            pixel[n*n*ICONS]=((DWORD)(alpha/2)<<24)|RGB(GetBValue(ink)*alpha/510,GetGValue(ink)*alpha/510,GetRValue(ink)*alpha/510);
        }
    }
    DeleteDC(tmp); DeleteObject(scratch);
    SelectObject(atlas,next); if(sprites) DeleteObject(sprites);
    sprites=next; iconSize=n; iconPanel=panel; iconInk=ink;
}
static void flat(HDC dc,int x,int y,int w,int h,int id,int enabledIcon) {
    if(id>=EXT_BASE && id<EXT_BASE+numberedCount) {
        int kind=builtExtensions[id-EXT_BASE].kind;
        id=kind==EXT_PANE?PANE0+2:kind==EXT_BAR?TOOLBAR:RUN;
    }
    int n=iconSize,l=dip(x+w/2)-n/2,t=dip(y+h/2)-n/2;
    RECT bounds={l,t,l+n,t+n};
    if(n && id>0 && id<ICONS && RectVisible(dc,&bounds))
        AlphaBlend(dc,l,t,n,n,atlas,id*n,enabledIcon?0:n,n,n,(BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
}
