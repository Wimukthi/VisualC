/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Controls that Windows cannot show in a dark window, drawn here instead, and
   the list, tree and rich text controls in the colors of the form. A program
   only contains this file when a form uses one of them. */
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define COBJMACROS
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <richedit.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include "widgets.h"
#include "smooth.inc"
#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"uxtheme.lib")
#pragma comment(lib,"shell32.lib")
typedef struct {
    int kind,low,high,step,jump,value,align,show,busy,sortable;
    int hot,down,held;          /* Part below the mouse, part being pressed. */
    Look look; HFONT font;
    wchar_t **items; int count,at;
    int date,page;              /* Chosen day and the first day of the month on view. */
    HWND edit,popup,owner;
    const wchar_t *link,*cue;
    int column,descending,dpi,pending; /* List view. */
    COLORREF ink;               /* Text color of the rich text so far. */
} W;
enum { TICK=1, REPEAT, CLOSE_POPUP };
static int quiet; /* The program makes the change, so no event follows. */
static W *data(HWND w) { return (W *)GetPropW(w,L"VCWidget"); }
static int dp(HWND w,int n) { return MulDiv(n,(int)GetDpiForWindow(w),96); }
static COLORREF mix(COLORREF a,COLORREF b,int p) {
    return RGB((GetRValue(a)*p+GetRValue(b)*(100-p))/100,(GetGValue(a)*p+GetGValue(b)*(100-p))/100,(GetBValue(a)*p+GetBValue(b)*(100-p))/100);
}
static COLORREF own_color(HWND w,const W *d,PCWSTR name,COLORREF usual) {
    int rgb=d->look.contrast?0:(int)(INT_PTR)GetPropW(w,name);
    if(!rgb) return usual;
    rgb--; return RGB(rgb>>16&255,rgb>>8&255,rgb&255);
}
static COLORREF behind(HWND w,const W *d,COLORREF usual) { return own_color(w,d,L"VCBack",usual); }
static COLORREF ink(HWND w,const W *d,COLORREF usual) {
    if(!IsWindowEnabled(w)) return d->look.contrast?GetSysColor(COLOR_GRAYTEXT):mix(d->look.fg,d->look.bg,45);
    COLORREF b=behind(w,d,d->look.bg);
    if(usual==d->look.fg && GetPropW(w,L"VCBack") && !d->look.contrast) usual=GetRValue(b)*3+GetGValue(b)*6+GetBValue(b)>1400?RGB(26,34,48):RGB(240,244,250);
    return own_color(w,d,L"VCColor",usual);
}
static COLORREF chosen(const W *d) { return d->look.contrast?GetSysColor(COLOR_HIGHLIGHT):RGB(26,104,213); }
static COLORREF chosen_ink(const W *d) { return d->look.contrast?GetSysColor(COLOR_HIGHLIGHTTEXT):RGB(255,255,255); }
static COLORREF edge(const W *d) { return d->look.contrast?d->look.fg:mix(d->look.fg,d->look.bg,35); }
static void tell(HWND w,int code) {
    SendMessageW(GetParent(w),WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(w),code),(LPARAM)w);
}
static void tell_change(HWND w) { if(!quiet) tell(w,BN_CLICKED); }

/* ---- drawing */
static void fill(HDC dc,int x,int y,int w,int h,COLORREF c) {
    RECT r={x,y,x+w,y+h}; SetDCBrushColor(dc,c); FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void rounded(HDC dc,int x,int y,int w,int h,int round,COLORREF body,COLORREF border) {
    smooth_round(dc,x,y,w,h,round,body,border,1);
}
static void words(HDC dc,PCWSTR s,RECT r,COLORREF c,UINT flags) {
    SetTextColor(dc,c); DrawTextW(dc,s,-1,&r,flags|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
}
static void arrow(HDC dc,int x,int y,int n,int way,COLORREF c) { smooth_arrow(dc,(float)x,(float)y,(float)n,way,c); }
static int text_width(HWND w,const W *d,PCWSTR s) {
    HDC dc=GetDC(w); HGDIOBJ old=SelectObject(dc,d->font?d->font:GetStockObject(DEFAULT_GUI_FONT)); SIZE size={0};
    GetTextExtentPoint32W(dc,s,(int)wcslen(s),&size); SelectObject(dc,old); ReleaseDC(w,dc); return size.cx;
}
static int text_height(HWND w,const W *d) {
    HDC dc=GetDC(w); HGDIOBJ old=SelectObject(dc,d->font?d->font:GetStockObject(DEFAULT_GUI_FONT)); TEXTMETRICW t;
    GetTextMetricsW(dc,&t); SelectObject(dc,old); ReleaseDC(w,dc); return t.tmHeight;
}

/* ---- items of tabs and status bars */
static int insert(W *d,PCWSTR s) {
    wchar_t **more=realloc(d->items,((size_t)d->count+1)*sizeof *more),*copy=_wcsdup(s);
    if(more) d->items=more;
    if(!more || !copy) { free(copy); return -1; }
    d->items[d->count]=copy; return d->count++;
}
static void forget(W *d,int i) {
    free(d->items[i]); d->count--;
    memmove(d->items+i,d->items+i+1,(size_t)(d->count-i)*sizeof *d->items);
}
/* Where item i starts and ends. Tabs shrink together when they do not fit.
   In a status bar the first part takes the room the others leave. */
static RECT part(HWND w,const W *d,int i) {
    RECT r; GetClientRect(w,&r); int all=0,start=0,own=0,pad=dp(w,d->kind==W_TABS?30:22);
    for(int j=0;j<d->count;j++) {
        int n=text_width(w,d,d->items[j])+pad;
        if(d->kind==W_TABS) n=max(n,dp(w,56)); else if(!j) continue;
        if(j<i) start+=n;
        if(j==i) own=n;
        all+=n;
    }
    if(d->kind==W_STATUS) {
        int first=max(0,r.right-all);
        if(i) { r.left=first+start; r.right=r.left+own; } else r.right=first;
        return r;
    }
    if(all>r.right && all) { start=MulDiv(start,r.right,all); own=MulDiv(own,r.right,all); }
    r.left=start; r.right=start+own; r.bottom=text_height(w,d)+dp(w,14);
    return r;
}
static int part_at(HWND w,const W *d,int x,int y) {
    POINT p={x,y};
    for(int i=0;i<d->count;i++) { RECT r=part(w,d,i); if(PtInRect(&r,p)) return i; }
    return -1;
}
static void choose_tab(HWND w,W *d,int i) {
    if(i<0 || i>=d->count || i==d->at) return;
    d->at=i; InvalidateRect(w,NULL,FALSE);
    SendMessageW(GetParent(w),VCM_PAGES,0,0); tell_change(w);
}
static void paint_tabs(HWND w,const W *d,HDC dc,RECT all) {
    int head=text_height(w,d)+dp(w,14),focus=GetFocus()==w; COLORREF body=behind(w,d,d->look.bg);
    fill(dc,0,0,all.right,all.bottom,d->look.bg);
    rounded(dc,0,head-1,all.right,all.bottom-head+1,0,body,edge(d));
    for(int i=0;i<d->count;i++) {
        RECT r=part(w,d,i); int on=i==d->at,width=r.right-r.left-1;
        rounded(dc,r.left,on?0:dp(w,2),width+1,head-(on?0:dp(w,2)),0,on?body:d->hot==i?mix(d->look.accent,d->look.face,15):d->look.face,edge(d));
        if(on) { fill(dc,r.left+1,head-1,width-1,1,body); fill(dc,r.left,0,width+1,dp(w,3),d->look.accent); }
        r.left+=dp(w,8); r.right-=dp(w,8);
        words(dc,d->items[i],r,on?(d->look.contrast?d->look.fg:own_color(w,d,L"VCColor",IsWindowEnabled(w)?d->look.accent:mix(d->look.fg,d->look.bg,45))):ink(w,d,d->look.fg),DT_CENTER);
        if(on && focus) { smooth_round(dc,r.left-dp(w,3),r.top+dp(w,5),r.right-r.left+dp(w,6),r.bottom-r.top-dp(w,10),dp(w,6),NO_FILL,d->look.accent,1); }
    }
}
static void paint_status(HWND w,const W *d,HDC dc,RECT all) {
    fill(dc,0,0,all.right,all.bottom,behind(w,d,mix(d->look.face,d->look.bg,55))); fill(dc,0,0,all.right,1,edge(d));
    for(int i=0;i<d->count;i++) {
        RECT r=part(w,d,i);
        if(i) fill(dc,r.left,dp(w,5),1,all.bottom-dp(w,9),edge(d));
        r.left+=dp(w,10); r.right-=dp(w,10); words(dc,d->items[i],r,ink(w,d,d->look.fg),DT_LEFT);
    }
}

/* ---- numbers */
static int bounded(const W *d,int v) { return max(d->low,min(v,d->high)); }
static void place_edit(HWND w,W *d) {
    RECT r; GetClientRect(w,&r); int h=min(text_height(w,d),max(1,r.bottom-dp(w,4)));
    SetWindowPos(d->edit,NULL,dp(w,8),(r.bottom-h)/2,max(1,r.right-dp(w,8+28)),h,SWP_NOZORDER|SWP_NOACTIVATE);
}
static void write_number(W *d) {
    wchar_t s[20]; swprintf(s,20,L"%d",d->value); quiet++; SetWindowTextW(d->edit,s); quiet--;
}
static void set_value(HWND w,W *d,int v) {
    v=bounded(d,v); int same=v==d->value; d->value=v;
    if(d->edit) write_number(d);
    if(!same) { InvalidateRect(w,NULL,FALSE); tell_change(w); }
}
static void move_value(HWND w,W *d,int by) {
    long long v=(long long)d->value+by; set_value(w,d,(int)max((long long)d->low,min(v,(long long)d->high)));
}
/* Arrow keys change the number and only digits can be typed. */
static LRESULT CALLBACK number_edit(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR unused) {
    HWND w=GetParent(c); W *d=data(w); (void)unused;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(c,number_edit,id);
    else if(d && msg==WM_KEYDOWN && (wp==VK_UP || wp==VK_DOWN || wp==VK_PRIOR || wp==VK_NEXT)) {
        move_value(w,d,(wp==VK_UP?1:wp==VK_DOWN?-1:0)*d->step+(wp==VK_PRIOR?1:wp==VK_NEXT?-1:0)*d->jump);
        SendMessageW(c,EM_SETSEL,0,-1); return 0;
    } else if(d && msg==WM_MOUSEWHEEL) { move_value(w,d,GET_WHEEL_DELTA_WPARAM(wp)>0?d->step:-d->step); return 0; }
    else if(d && msg==WM_CHAR && wp>=32 && !(wp>='0' && wp<='9') && !(wp=='-' && d->low<0)) { MessageBeep(MB_OK); return 0; }
    return DefSubclassProc(c,msg,wp,lp);
}
static void paint_number(HWND w,const W *d,HDC dc,RECT all) {
    int on=IsWindowEnabled(w),side=dp(w,24),round=dp(w,8);
    COLORREF body=behind(w,d,on?d->look.field:d->look.bg);
    fill(dc,0,0,all.right,all.bottom,d->look.bg);
    rounded(dc,0,0,all.right,all.bottom,round,body,GetFocus()==d->edit?d->look.accent:edge(d));
    for(int i=0;i<2;i++) {
        int y=i?all.bottom/2:1,h=all.bottom/2-1;
        if(d->hot==i+1 || d->down==i+1) fill(dc,all.right-side,y,side-dp(w,3),h,d->down==i+1?chosen(d):d->look.face);
        arrow(dc,all.right-side/2-dp(w,2),y+h/2,max(2,dp(w,3)),i?0:1,d->down==i+1?chosen_ink(d):ink(w,d,d->look.fg));
    }
}
static void paint_progress(HWND w,const W *d,HDC dc,RECT all) {
    int round=min(all.bottom,dp(w,8)); long long range=max(1,(long long)d->high-d->low);
    COLORREF bar=own_color(w,d,L"VCColor",d->look.contrast?chosen(d):IsWindowEnabled(w)?RGB(26,104,213):mix(d->look.fg,d->look.bg,35));
    fill(dc,0,0,all.right,all.bottom,d->look.bg);
    rounded(dc,0,0,all.right,all.bottom,round,behind(w,d,d->look.face),d->look.contrast?d->look.fg:behind(w,d,d->look.face));
    int from=0,to=(int)(((long long)d->value-d->low)*all.right/range);
    if(d->busy) { int third=all.right/3; from=d->at*(all.right+third)/100-third; to=from+third; }
    HRGN clip=CreateRectRgn(max(0,from),0,min(all.right,to),all.bottom); int saved=SaveDC(dc);
    ExtSelectClipRgn(dc,clip,RGN_AND); rounded(dc,0,0,all.right,all.bottom,round,bar,bar); RestoreDC(dc,saved);
    if(d->show && !d->busy) {
        /* The words change their color where the bar passes below them. */
        wchar_t s[20]; swprintf(s,20,L"%d%%",(int)(((long long)d->value-d->low)*100/range));
        words(dc,s,all,d->look.fg,DT_CENTER);
        saved=SaveDC(dc); ExtSelectClipRgn(dc,clip,RGN_AND); words(dc,s,all,RGB(255,255,255),DT_CENTER); RestoreDC(dc,saved);
    }
    DeleteObject(clip);
}
/* The track of a slider, without the room for its number. */
static RECT track(HWND w,const W *d,int *upright) {
    RECT r; GetClientRect(w,&r); *upright=r.bottom>r.right;
    if(d->show) { if(*upright) r.bottom-=text_height(w,d)+dp(w,4); else r.right-=dp(w,48); }
    InflateRect(&r,*upright?0:-dp(w,13),*upright?-dp(w,13):0); return r;
}
static void drag_slider(HWND w,W *d,int x,int y) {
    int up; RECT r=track(w,d,&up); int length=max(1,up?r.bottom-r.top:r.right-r.left),at=up?r.bottom-y:x-r.left;
    long long v=d->low+((long long)max(0,min(at,length))*((long long)d->high-d->low)+length/2)/length;
    if(d->step>1) v=d->low+(v-d->low+d->step/2)/d->step*d->step;
    set_value(w,d,(int)min(v,(long long)d->high));
}
static void paint_slider(HWND w,const W *d,HDC dc,RECT all) {
    int up,thin=dp(w,4),knob=dp(w,9),on=IsWindowEnabled(w); RECT r=track(w,d,&up);
    int length=up?r.bottom-r.top:r.right-r.left,at=(int)(((long long)d->value-d->low)*length/max(1,(long long)d->high-d->low));
    int mx=(r.left+r.right)/2,my=(r.top+r.bottom)/2; COLORREF tone=on?own_color(w,d,L"VCColor",d->look.accent):mix(d->look.fg,d->look.bg,45),rest=d->look.contrast?d->look.fg:mix(d->look.fg,d->look.bg,25);
    fill(dc,0,0,all.right,all.bottom,behind(w,d,d->look.bg));
    if(up) {
        rounded(dc,mx-thin/2,r.top,thin,length,thin,rest,rest); rounded(dc,mx-thin/2,r.bottom-at,thin,max(1,at),thin,tone,tone);
        my=r.bottom-at;
    } else {
        rounded(dc,r.left,my-thin/2,length,thin,thin,rest,rest); rounded(dc,r.left,my-thin/2,max(1,at),thin,thin,tone,tone);
        mx=r.left+at;
    }
    if(GetFocus()==w) { int halo=knob+dp(w,3); COLORREF soft=mix(tone,behind(w,d,d->look.bg),35); smooth_oval(dc,mx-halo,my-halo,2*halo,2*halo,soft,soft,0); }
    smooth_oval(dc,mx-knob,my-knob,2*knob,2*knob,d->held || d->hot==1?tone:d->look.field,tone,dp(w,2));
    if(d->show) {
        wchar_t s[20]; swprintf(s,20,L"%d",d->value); RECT t=all;
        if(up) t.top=r.bottom+dp(w,10); else t.left=r.right+dp(w,10);
        words(dc,s,t,ink(w,d,d->look.fg),up?DT_CENTER:DT_RIGHT);
    }
}

/* ---- dates, counted in days since 30 December 1899 */
static int day_number(int y,int m,int d) {
    y+=(m-1)/12; m=(m-1)%12+1; if(m<1) { m+=12; y--; }
    int a=(14-m)/12,b=y+4800-a,c=m+12*a-3;
    return d+(153*c+2)/5+365*b+b/4-b/100+b/400-32045-2415019;
}
static SYSTEMTIME day_parts(int n) {
    int a=n+2415019+32044,b=(4*a+3)/146097,c=a-146097*b/4,d=(4*c+3)/1461,e=c-1461*d/4,m=(5*e+2)/153;
    SYSTEMTIME t={0}; t.wDay=(WORD)(e-(153*m+2)/5+1); t.wMonth=(WORD)(m+3-12*(m/10)); t.wYear=(WORD)(100*b+d-4800+m/10);
    t.wDayOfWeek=(WORD)(((n+6)%7+7)%7); return t;
}
enum { FIRST_DAY=-36522, LAST_DAY=2958465 }; /* 1800 to 9999. */
static int month_start(int n) { SYSTEMTIME t=day_parts(n); return day_number(t.wYear,t.wMonth,1); }
static int month_days(int start) { SYSTEMTIME t=day_parts(start); return day_number(t.wYear,t.wMonth+1,1)-start; }
static int add_months(int n,int months) {
    SYSTEMTIME t=day_parts(n); int first=day_number(t.wYear+(t.wMonth-1+months+1200)/12-100,(t.wMonth-1+months+1200)%12+1,1);
    return first+min((int)t.wDay,month_days(first))-1;
}
static int today(void) { SYSTEMTIME t; GetLocalTime(&t); return day_number(t.wYear,t.wMonth,t.wDay); }
static int read_date(PCWSTR s) {
    int y,m,d; wchar_t extra;
    if(swscanf(s,L"%4d-%2d-%2d%lc",&y,&m,&d,&extra)!=3 || y<1800 || m<1 || m>12 || d<1) return 0;
    int first=day_number(y,m,1); return d<=month_days(first)?first+d-1:0;
}
static void date_text(int n,wchar_t *s,int size) {
    SYSTEMTIME t=day_parts(n); if(n) swprintf(s,size,L"%04d-%02d-%02d",t.wYear,t.wMonth,t.wDay); else *s=0;
}
static void close_popup(HWND w,W *d) {
    HWND p=d->popup; d->popup=NULL;
    if(p) { if(GetCapture()==p) ReleaseCapture(); DestroyWindow(p); InvalidateRect(w,NULL,FALSE); }
}
static void set_date(HWND w,W *d,int n) {
    n=n?max(FIRST_DAY,min(n,LAST_DAY)):0; if(!n && d->kind==W_CALENDAR) n=today();
    int same=n==d->date; d->date=n; d->page=month_start(n?n:today());
    InvalidateRect(w,NULL,FALSE);
    if(d->popup) { W *p=data(d->popup); p->date=n; p->page=d->page; InvalidateRect(d->popup,NULL,FALSE); }
    if(!same) tell_change(w);
}
static int week_start(void) { DWORD n=6; GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT,LOCALE_IFIRSTDAYOFWEEK|LOCALE_RETURN_NUMBER,(wchar_t *)&n,2); return (int)(n+1)%7; }
/* The grid: a title row, a row of day names and six weeks. */
static RECT cell_rect(RECT all,int row,int column) {
    return (RECT){all.left+(all.right-all.left)*column/7,all.top+(all.bottom-all.top)*row/8,all.left+(all.right-all.left)*(column+1)/7,all.top+(all.bottom-all.top)*(row+1)/8};
}
static RECT inner(HWND w) { RECT r; GetClientRect(w,&r); InflateRect(&r,-dp(w,6),-dp(w,4)); return r; }
static int first_cell(const W *d) { return d->page-(day_parts(d->page).wDayOfWeek-week_start()+7)%7; }
static void paint_calendar(HWND w,const W *d,HDC dc,RECT all) {
    RECT r=inner(w); wchar_t s[80]; int first=first_cell(d),now=today(),month=day_parts(d->page).wMonth; SYSTEMTIME t=day_parts(d->page);
    COLORREF body=behind(w,d,d->look.field),tone=ink(w,d,d->look.fg),pale=mix(tone,body,45);
    fill(dc,0,0,all.right,all.bottom,d->look.bg);
    rounded(dc,0,0,all.right,all.bottom,d->owner?0:dp(w,8),body,GetFocus()==w || d->owner?d->look.accent:edge(d));
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,0,&t,L"MMMM yyyy",s,80,NULL);
    RECT title=cell_rect(r,0,2); title.right=cell_rect(r,0,4).right; words(dc,s,title,tone,DT_CENTER);
    for(int i=0;i<4;i++) {
        int column=i<2?i:i+3; RECT b=cell_rect(r,0,column); int x=(b.left+b.right)/2,y=(b.top+b.bottom)/2,n=max(3,dp(w,4));
        if(d->hot==-10-i) { RECT f=b; InflateRect(&f,-dp(w,4),-dp(w,3)); rounded(dc,f.left,f.top,f.right-f.left,f.bottom-f.top,dp(w,6),d->look.face,d->look.face); }
        if(i==0 || i==3) { arrow(dc,x-n/2-1,y,n,i?3:2,tone); arrow(dc,x+n/2+1,y,n,i?3:2,tone); } else arrow(dc,x,y,n,i==1?2:3,tone);
    }
    for(int i=0;i<7;i++) {
        t=day_parts(first+i); GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,0,&t,L"ddd",s,80,NULL); s[2]=0; words(dc,s,cell_rect(r,1,i),pale,DT_CENTER);
    }
    for(int i=0;i<42;i++) {
        int n=first+i; RECT c=cell_rect(r,2+i/7,i%7); t=day_parts(n); swprintf(s,80,L"%d",t.wDay);
        int size=min(c.right-c.left,c.bottom-c.top)-dp(w,2),x=(c.left+c.right-size)/2,y=(c.top+c.bottom-size)/2,on=n==d->date;
        int wide=min(c.right-c.left-dp(w,2),max(size,dp(w,30))); x=(c.left+c.right-wide)/2;
        if(on) rounded(dc,x,y,wide,size,dp(w,8),chosen(d),chosen(d));
        else if(d->hot==100+i) rounded(dc,x,y,wide,size,dp(w,8),d->look.face,d->look.face);
        if(n==now && !on) smooth_round(dc,x,y,wide,size,dp(w,8),NO_FILL,d->look.accent,1);
        words(dc,s,c,on?chosen_ink(d):t.wMonth==month?tone:pale,DT_CENTER);
    }
}
/* -10 to -13 are the arrows, 100 and up the days. */
static int calendar_hit(HWND w,int x,int y) {
    RECT r=inner(w); POINT p={x,y};
    for(int i=0;i<4;i++) { RECT b=cell_rect(r,0,i<2?i:i+3); if(PtInRect(&b,p)) return -10-i; }
    for(int i=0;i<42;i++) { RECT b=cell_rect(r,2+i/7,i%7); if(PtInRect(&b,p)) return 100+i; }
    return 0;
}
static int date_key(HWND w,W *d,int key) {
    int n=d->date?d->date:today(),ctrl=GetKeyState(VK_CONTROL)<0,wide=d->popup || d->kind==W_CALENDAR;
    switch(key) {
    case VK_LEFT: n--; break;
    case VK_RIGHT: n++; break;
    case VK_UP: n+=wide?-7:1; break;
    case VK_DOWN: n+=wide?7:-1; break;
    case VK_PRIOR: n=add_months(n,ctrl?-12:-1); break;
    case VK_NEXT: n=add_months(n,ctrl?12:1); break;
    case VK_HOME: n=month_start(n); break;
    case VK_END: n=month_start(n); n+=month_days(n)-1; break;
    default: return 0;
    }
    set_date(w,d,n); return 1;
}
static void open_popup(HWND w,W *d) {
    RECT r; GetWindowRect(w,&r); int width=max(r.right-r.left,dp(w,264)),height=dp(w,248);
    MONITORINFO m={sizeof m}; GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&m);
    int x=max(m.rcWork.left,min(r.left,m.rcWork.right-width)),y=r.bottom+height>m.rcWork.bottom && r.top-height>=m.rcWork.top?r.top-height:r.bottom;
    HWND p=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"VisualC.Popup",L"",WS_POPUP,x,y,width,height,w,NULL,GetModuleHandleW(NULL),NULL);
    if(!p) return;
    WidgetInfo info={W_CALENDAR}; vc_widget_open(p,&info); vc_widget_look(p,&d->look); SendMessageW(p,WM_SETFONT,(WPARAM)d->font,0);
    W *c=data(p); c->owner=w; c->date=d->date; c->page=month_start(d->date?d->date:today());
    d->popup=p; ShowWindow(p,SW_SHOWNOACTIVATE); SetCapture(p); InvalidateRect(w,NULL,FALSE);
}
static void click_calendar(HWND w,W *d,int x,int y) {
    static const int step[]={-12,-1,1,12};
    int at=calendar_hit(w,x,y); RECT all; GetClientRect(w,&all);
    if(d->owner && (x<0 || y<0 || x>=all.right || y>=all.bottom)) { close_popup(d->owner,data(d->owner)); return; }
    if(at<0) { int next=add_months(d->page,step[-10-at]); if(next>FIRST_DAY && next<LAST_DAY) d->page=next; InvalidateRect(w,NULL,FALSE); return; }
    if(at<100) return;
    int n=first_cell(d)+at-100;
    if(d->owner) { HWND owner=d->owner; W *o=data(owner); close_popup(owner,o); set_date(owner,o,n); }
    else set_date(w,d,n);
}
static void paint_date(HWND w,const W *d,HDC dc,RECT all) {
    int on=IsWindowEnabled(w),n=dp(w,4); wchar_t s[80]; RECT r=all;
    fill(dc,0,0,all.right,all.bottom,d->look.bg);
    rounded(dc,0,0,all.right,all.bottom,dp(w,8),behind(w,d,on?d->look.field:d->look.bg),GetFocus()==w || d->popup?d->look.accent:edge(d));
    r.left+=dp(w,8); r.right-=dp(w,26);
    if(d->date) { SYSTEMTIME t=day_parts(d->date); GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,DATE_SHORTDATE,&t,NULL,s,80,NULL); words(dc,s,r,ink(w,d,d->look.fg),DT_LEFT); }
    else words(dc,d->cue?d->cue:L"No date",r,mix(d->look.fg,d->look.bg,50),DT_LEFT);
    arrow(dc,all.right-dp(w,14),all.bottom/2,n,0,ink(w,d,d->look.fg));
}

/* ---- links */
static RECT link_rect(HWND w,const W *d,PCWSTR s) {
    RECT r; GetClientRect(w,&r); int width=min(r.right,text_width(w,d,s)),h=min(r.bottom,text_height(w,d));
    r.left=d->align==2?(r.right-width)/2:d->align==3?r.right-width:0; r.right=r.left+width;
    r.top=(r.bottom-h)/2; r.bottom=r.top+h; return r;
}
static void paint_link(HWND w,const W *d,HDC dc,RECT all) {
    wchar_t s[300]; GetWindowTextW(w,s,300); RECT r=link_rect(w,d,s); COLORREF c=ink(w,d,d->look.contrast?GetSysColor(COLOR_HOTLIGHT):d->look.accent);
    fill(dc,0,0,all.right,all.bottom,behind(w,d,d->look.bg)); words(dc,s,r,c,DT_LEFT);
    if(IsWindowEnabled(w)) fill(dc,r.left,r.bottom-dp(w,2),r.right-r.left,d->hot?dp(w,2):1,c);
    if(GetFocus()==w) { InflateRect(&r,0,dp(w,1)); SetTextColor(dc,d->look.fg); SetBkColor(dc,d->look.bg); DrawFocusRect(dc,&r); }
}
static void follow(HWND w,W *d) {
    if(d->link && *d->link) ShellExecuteW(GetParent(w),L"open",d->link,NULL,NULL,SW_SHOWNORMAL);
    tell_change(w);
}

/* ---- one window procedure for everything drawn above */
static void value_text(const W *d,wchar_t *s,int n) {
    if(d->kind==W_DATE || d->kind==W_CALENDAR) date_text(d->date,s,n);
    else if(d->edit) GetWindowTextW(d->edit,s,n);
    else swprintf(s,n,L"%d",d->value);
}
static int has_value(const W *d) { return d->kind>=W_PROGRESS && d->kind<=W_CALENDAR; }
static void paint(HWND w,W *d,HDC dc) {
    RECT r; GetClientRect(w,&r); int saved=SaveDC(dc);
    SelectObject(dc,d->font?d->font:GetStockObject(DEFAULT_GUI_FONT)); SetBkMode(dc,TRANSPARENT);
    switch(d->kind) {
    case W_TABS: paint_tabs(w,d,dc,r); break;
    case W_PROGRESS: paint_progress(w,d,dc,r); break;
    case W_SLIDER: paint_slider(w,d,dc,r); break;
    case W_NUMBER: paint_number(w,d,dc,r); break;
    case W_DATE: paint_date(w,d,dc,r); break;
    case W_CALENDAR: paint_calendar(w,d,dc,r); break;
    case W_LINK: paint_link(w,d,dc,r); break;
    case W_STATUS: paint_status(w,d,dc,r); break;
    }
    RestoreDC(dc,saved);
}
static int hot_part(HWND w,const W *d,int x,int y) {
    RECT r; GetClientRect(w,&r);
    if(d->kind==W_TABS) return part_at(w,d,x,y);
    if(d->kind==W_CALENDAR) return calendar_hit(w,x,y);
    if(d->kind==W_NUMBER) return x>=r.right-dp(w,24)?(y<r.bottom/2?1:2):0;
    if(d->kind==W_LINK) { wchar_t s[300]; GetWindowTextW(w,s,300); RECT l=link_rect(w,d,s); return PtInRect(&l,(POINT){x,y}); }
    return d->kind==W_SLIDER;
}
static LRESULT CALLBACK widget_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    W *d=data(w); int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
    if(!d) return DefWindowProcW(w,msg,wp,lp);
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: case WM_PRINTCLIENT: {
        PAINTSTRUCT ps; RECT r; GetClientRect(w,&r);
        HDC target=msg==WM_PAINT?BeginPaint(w,&ps):(HDC)wp,dc=CreateCompatibleDC(target);
        HBITMAP sheet=CreateCompatibleBitmap(target,max(1,r.right),max(1,r.bottom)); HGDIOBJ old=SelectObject(dc,sheet);
        paint(w,d,dc); BitBlt(target,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
        SelectObject(dc,old); DeleteObject(sheet); DeleteDC(dc);
        if(msg==WM_PAINT) EndPaint(w,&ps);
        return 0;
    }
    case WM_SETFONT:
        d->font=(HFONT)wp;
        if(d->edit) { SendMessageW(d->edit,WM_SETFONT,wp,0); place_edit(w,d); }
        InvalidateRect(w,NULL,FALSE); return 0;
    case WM_GETFONT: return (LRESULT)d->font;
    case WM_SIZE: if(d->edit) place_edit(w,d); close_popup(w,d); InvalidateRect(w,NULL,FALSE); return 0;
    case WM_ENABLE:
        if(d->edit) EnableWindow(d->edit,(BOOL)wp);
        close_popup(w,d); InvalidateRect(w,NULL,FALSE); return 0;
    case WM_SETTEXT:
        if(has_value(d)) {
            quiet++;
            if(d->kind==W_DATE || d->kind==W_CALENDAR) set_date(w,d,read_date((PCWSTR)lp)); else set_value(w,d,_wtoi((PCWSTR)lp));
            quiet--; return TRUE;
        } else { LRESULT r=DefWindowProcW(w,msg,wp,lp); InvalidateRect(w,NULL,FALSE); return r; }
    case WM_GETTEXTLENGTH: if(has_value(d)) { wchar_t s[40]; value_text(d,s,40); return (LRESULT)wcslen(s); } break;
    case WM_GETTEXT:
        if(has_value(d)) { wchar_t s[40]; value_text(d,s,40); if(!wp) return 0; lstrcpynW((wchar_t *)lp,s,(int)wp); return lstrlenW((PCWSTR)lp); }
        break;
    /* Values. */
    case SBM_GETPOS: return d->value;
    case SBM_SETPOS: { int old=d->value; quiet++; set_value(w,d,(int)wp); quiet--; return old; }
    case SBM_SETRANGE: case SBM_SETRANGEREDRAW:
        d->low=(int)wp; d->high=max((int)wp,(int)lp); quiet++; set_value(w,d,d->value); quiet--; InvalidateRect(w,NULL,FALSE); return 0;
    case VCM_GETDATE: return d->kind==W_DATE || d->kind==W_CALENDAR?d->date:0;
    case VCM_SETDATE: if(d->kind==W_DATE || d->kind==W_CALENDAR) { quiet++; set_date(w,d,(int)lp); quiet--; } return 0;
    /* Items. */
    case LB_ADDSTRING: { int i=insert(d,(PCWSTR)lp); InvalidateRect(w,NULL,FALSE); return i; }
    case LB_DELETESTRING:
        if((int)wp<0 || (int)wp>=d->count) return LB_ERR;
        forget(d,(int)wp); if(d->at>(int)wp || d->at>=d->count) d->at=max(0,d->at-1);
        if(d->kind==W_TABS) SendMessageW(GetParent(w),VCM_PAGES,0,0);
        InvalidateRect(w,NULL,FALSE); return d->count;
    case LB_RESETCONTENT: while(d->count) forget(d,d->count-1); d->at=0; InvalidateRect(w,NULL,FALSE); return 0;
    case LB_GETCOUNT: return d->count;
    case LB_GETCURSEL: return d->count?d->at:LB_ERR;
    case LB_SETCURSEL:
        if((int)wp<0 || (int)wp>=d->count) return LB_ERR;
        quiet++; if(d->kind==W_TABS) choose_tab(w,d,(int)wp); else d->at=(int)wp; quiet--; return (LRESULT)wp;
    case LB_GETTEXTLEN: return (int)wp>=0 && (int)wp<d->count?(LRESULT)wcslen(d->items[wp]):LB_ERR;
    case LB_GETTEXT: if((int)wp<0 || (int)wp>=d->count) return LB_ERR; wcscpy((wchar_t *)lp,d->items[wp]); return (LRESULT)wcslen(d->items[wp]);
    case VCM_GETCELL: case VCM_SETCELL: {
        Cell *c=(Cell *)lp;
        if(c->column || c->row<0 || c->row>=d->count) return 0;
        if(msg==VCM_GETCELL) { lstrcpynW(c->text,d->items[c->row],c->size); return 1; }
        wchar_t *copy=_wcsdup(c->value); if(!copy) return 0;
        free(d->items[c->row]); d->items[c->row]=copy; InvalidateRect(w,NULL,FALSE); return 1;
    }
    /* Mouse. */
    case WM_MOUSEMOVE: {
        if(d->held && d->kind==W_SLIDER) { drag_slider(w,d,x,y); return 0; }
        int now=hot_part(w,d,x,y);
        if(now!=d->hot) { TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,w,0}; TrackMouseEvent(&t); d->hot=now; InvalidateRect(w,NULL,FALSE); }
        return 0;
    }
    case WM_MOUSELEAVE: d->hot=d->kind==W_TABS?-1:0; InvalidateRect(w,NULL,FALSE); return 0;
    case WM_LBUTTONDBLCLK: case WM_LBUTTONDOWN:
        if(d->kind==W_DATE) { SetFocus(w); if(d->popup) close_popup(w,d); else open_popup(w,d); return 0; }
        if(d->kind==W_CALENDAR) { if(!d->owner) SetFocus(w); click_calendar(w,d,x,y); return 0; }
        if(d->kind==W_TABS) { int i=part_at(w,d,x,y); if(i>=0) { SetFocus(w); choose_tab(w,d,i); InvalidateRect(w,NULL,FALSE); } return 0; }
        if(d->kind==W_SLIDER) { SetFocus(w); d->held=1; SetCapture(w); drag_slider(w,d,x,y); InvalidateRect(w,NULL,FALSE); return 0; }
        if(d->kind==W_LINK && hot_part(w,d,x,y)) { SetFocus(w); d->held=1; SetCapture(w); return 0; }
        if(d->kind==W_NUMBER) {
            SetFocus(d->edit); d->down=hot_part(w,d,x,y);
            if(d->down) { move_value(w,d,d->down==1?d->step:-d->step); SetCapture(w); SetTimer(w,REPEAT,400,NULL); InvalidateRect(w,NULL,FALSE); }
            return 0;
        }
        if(d->kind==W_STATUS) { int i=part_at(w,d,x,y); if(i>=0) { d->at=i; tell_change(w); } }
        return 0;
    case WM_LBUTTONUP: {
        int pressed=d->held; d->held=0; d->down=0; KillTimer(w,REPEAT);
        if(GetCapture()==w && !d->owner) ReleaseCapture();
        InvalidateRect(w,NULL,FALSE);
        if(pressed && d->kind==W_LINK && hot_part(w,d,x,y)) follow(w,d);
        return 0;
    }
    case WM_CAPTURECHANGED:
        d->held=0; d->down=0; KillTimer(w,REPEAT); InvalidateRect(w,NULL,FALSE);
        /* Another window took the mouse, so the open calendar closes. */
        if(d->owner && data(d->owner) && data(d->owner)->popup==w) PostMessageW(d->owner,WM_TIMER,CLOSE_POPUP,0);
        return 0;
    case WM_MOUSEWHEEL:
        if(d->kind==W_SLIDER) { move_value(w,d,GET_WHEEL_DELTA_WPARAM(wp)>0?d->step:-d->step); return 0; }
        if(d->kind==W_DATE || d->kind==W_CALENDAR) { set_date(w,d,add_months(d->date?d->date:today(),GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1)); return 0; }
        break;
    case WM_SETCURSOR: if(d->kind==W_LINK && d->hot && LOWORD(lp)==HTCLIENT) { SetCursor(LoadCursorW(NULL,IDC_HAND)); return TRUE; } break;
    case WM_TIMER:
        if(wp==TICK) { d->at=(d->at+2)%100; InvalidateRect(w,NULL,FALSE); }
        if(wp==REPEAT && d->down) { SetTimer(w,REPEAT,60,NULL); move_value(w,d,d->down==1?d->step:-d->step); }
        if(wp==CLOSE_POPUP) close_popup(w,d);
        return 0;
    /* Keyboard. */
    case WM_GETDLGCODE: {
        const MSG *m=(const MSG *)lp; int key=m && m->message==WM_KEYDOWN?(int)m->wParam:0;
        if(key==VK_RETURN && (d->kind==W_LINK || d->popup)) return DLGC_WANTMESSAGE;
        if(key==VK_ESCAPE && d->popup) return DLGC_WANTMESSAGE;
        return DLGC_WANTARROWS;
    }
    case WM_SYSKEYDOWN: if(d->kind==W_DATE && (wp==VK_DOWN || wp==VK_UP)) { if(d->popup) close_popup(w,d); else open_popup(w,d); return 0; } break;
    case WM_KEYDOWN: {
        int key=(int)wp;
        if(d->kind==W_TABS) {
            if(key==VK_LEFT || key==VK_UP) choose_tab(w,d,d->at-1);
            if(key==VK_RIGHT || key==VK_DOWN) choose_tab(w,d,d->at+1);
            if(key==VK_HOME) choose_tab(w,d,0);
            if(key==VK_END) choose_tab(w,d,d->count-1);
            return 0;
        }
        if(d->kind==W_SLIDER) {
            if(key==VK_LEFT || key==VK_DOWN) move_value(w,d,-d->step);
            if(key==VK_RIGHT || key==VK_UP) move_value(w,d,d->step);
            if(key==VK_PRIOR) move_value(w,d,d->jump);
            if(key==VK_NEXT) move_value(w,d,-d->jump);
            if(key==VK_HOME) set_value(w,d,d->low);
            if(key==VK_END) set_value(w,d,d->high);
            return 0;
        }
        if(d->kind==W_DATE && (key==VK_F4 || key==VK_SPACE)) { if(d->popup) close_popup(w,d); else open_popup(w,d); return 0; }
        if(d->popup && (key==VK_RETURN || key==VK_ESCAPE)) { close_popup(w,d); return 0; }
        if((d->kind==W_DATE || d->kind==W_CALENDAR) && date_key(w,d,key)) return 0;
        if(d->kind==W_LINK && (key==VK_RETURN || key==VK_SPACE)) { follow(w,d); return 0; }
        break;
    }
    case WM_SETFOCUS:
        if(d->edit) { SetFocus(d->edit); return 0; }
        InvalidateRect(w,NULL,FALSE); tell(w,BN_SETFOCUS); return 0;
    case WM_KILLFOCUS: close_popup(w,d); InvalidateRect(w,NULL,FALSE); if(!d->edit) tell(w,BN_KILLFOCUS); return 0;
    case WM_COMMAND:
        if((HWND)lp!=d->edit || !d->edit) break;
        if(HIWORD(wp)==EN_CHANGE && !quiet) {
            wchar_t s[20]; GetWindowTextW(d->edit,s,20); int v=bounded(d,_wtoi(s));
            if(v!=d->value) { d->value=v; tell_change(w); }
        }
        if(HIWORD(wp)==EN_SETFOCUS) { InvalidateRect(w,NULL,FALSE); tell(w,BN_SETFOCUS); }
        if(HIWORD(wp)==EN_KILLFOCUS) { write_number(d); InvalidateRect(w,NULL,FALSE); tell(w,BN_KILLFOCUS); }
        return 0;
    case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: {
        COLORREF body=behind(w,d,IsWindowEnabled(w)?d->look.field:d->look.bg);
        SetTextColor((HDC)wp,ink(w,d,d->look.fg)); SetBkColor((HDC)wp,body); SetDCBrushColor((HDC)wp,body); return (LRESULT)GetStockObject(DC_BRUSH);
    }
    case WM_NCDESTROY:
        close_popup(w,d); while(d->count) forget(d,d->count-1);
        free(d->items); RemovePropW(w,L"VCWidget"); free(d); return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}

/* ---- list view and tree view */
static COLORREF list_ink(HWND w,const W *d) { return ink(w,d,d->look.fg); }
/* The heading row ignores the dark theme, so it is painted here. */
static LRESULT CALLBACK heading_proc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR unused) {
    HWND w=GetParent(h); W *d=data(w); (void)unused;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,heading_proc,id);
    if(!d || msg==WM_ERASEBKGND) return d?1:DefSubclassProc(h,msg,wp,lp);
    if(msg==WM_PAINT || msg==WM_PRINTCLIENT) {
        PAINTSTRUCT ps; RECT all; GetClientRect(h,&all); HDC dc=msg==WM_PAINT?BeginPaint(h,&ps):(HDC)wp; int saved=SaveDC(dc);
        SelectObject(dc,d->font?d->font:GetStockObject(DEFAULT_GUI_FONT)); SetBkMode(dc,TRANSPARENT); fill(dc,0,0,all.right,all.bottom,d->look.face);
        for(int i=0,n=Header_GetItemCount(h);i<n;i++) {
            wchar_t s[130]=L""; RECT r; HDITEMW item={.mask=HDI_TEXT,.pszText=s,.cchTextMax=130}; SendMessageW(h,HDM_GETITEMW,(WPARAM)i,(LPARAM)&item);
            Header_GetItemRect(h,i,&r); fill(dc,r.right-1,dp(h,4),1,all.bottom-dp(h,8),edge(d));
            if(d->sortable && d->column==i+1) arrow(dc,r.right-dp(h,13),all.bottom/2,dp(h,4),d->descending?0:1,d->look.accent);
            r.left+=dp(h,7); r.right-=dp(h,d->sortable && d->column==i+1?24:5); words(dc,s,r,d->look.fg,DT_LEFT);
        }
        fill(dc,0,all.bottom-1,all.right,1,edge(d));
        RestoreDC(dc,saved); if(msg==WM_PAINT) EndPaint(h,&ps);
        return 0;
    }
    LRESULT result=DefSubclassProc(h,msg,wp,lp);
    if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP || msg==WM_MOUSELEAVE) InvalidateRect(h,NULL,FALSE);
    return result;
}
static int columns(HWND w) { return Header_GetItemCount(ListView_GetHeader(w)); }
static void cell_text(HWND w,int row,int column,wchar_t *s,int n) {
    LVITEMW item={.iSubItem=column,.pszText=s,.cchTextMax=n}; *s=0; SendMessageW(w,LVM_GETITEMTEXTW,(WPARAM)row,(LPARAM)&item);
}
static void put_cell(HWND w,int row,int column,PCWSTR s) {
    LVITEMW item={.iSubItem=column,.pszText=(wchar_t *)s}; SendMessageW(w,LVM_SETITEMTEXTW,(WPARAM)row,(LPARAM)&item);
}
/* One row as text. Tabs stand between the cells. The caller frees it. */
enum { CELL=1024 };
static wchar_t *row_words(HWND w,int row) {
    int n=max(1,columns(w)); wchar_t *s=malloc((size_t)n*CELL*sizeof *s); if(!s) return NULL;
    *s=0; size_t at=0;
    for(int i=0;i<n;i++) { if(i) s[at++]='\t'; cell_text(w,row,i,s+at,CELL-1); at+=wcslen(s+at); }
    while(at && s[at-1]=='\t') s[--at]=0;
    return s;
}
static int add_row(HWND w,PCWSTR text) {
    wchar_t *copy=_wcsdup(text); if(!copy) return -1;
    LVITEMW item={.mask=LVIF_TEXT,.iItem=INT_MAX}; wchar_t *at=copy; int row=-1,n=columns(w);
    for(int i=0;at && i<n;i++) {
        wchar_t *next=wcschr(at,'\t'); if(next) *next++=0;
        if(!i) { item.pszText=at; row=(int)SendMessageW(w,LVM_INSERTITEMW,0,(LPARAM)&item); } else put_cell(w,row,i,at);
        at=next;
    }
    free(copy); return row;
}
/* Numbers sort by their value, everything else the way Explorer does. */
static int CALLBACK compare_rows(LPARAM a,LPARAM b,LPARAM list) {
    HWND w=(HWND)list; const W *d=data(w); wchar_t s[260],t[260],*e,*f; cell_text(w,(int)a,d->column-1,s,260); cell_text(w,(int)b,d->column-1,t,260);
    double x=wcstod(s,&e),y=wcstod(t,&f); int r=e!=s && !*e && f!=t && !*f?(x>y)-(x<y):CompareStringEx(LOCALE_NAME_USER_DEFAULT,NORM_IGNORECASE|SORT_DIGITSASNUMBERS,s,-1,t,-1,NULL,NULL,0)-CSTR_EQUAL;
    return d->descending?-r:r;
}
static HTREEITEM tree_next(HWND w,HTREEITEM i) {
    HTREEITEM n=TreeView_GetChild(w,i);
    while(!n && i) { n=TreeView_GetNextSibling(w,i); if(!n) i=TreeView_GetParent(w,i); }
    return n;
}
/* Items are counted from top to bottom, closed branches included. */
static HTREEITEM tree_at(HWND w,int n) {
    HTREEITEM i=n<0?NULL:TreeView_GetRoot(w); while(i && n--) i=tree_next(w,i); return i;
}
static int tree_index(HWND w,HTREEITEM wanted) {
    int n=0; for(HTREEITEM i=TreeView_GetRoot(w);i;i=tree_next(w,i),n++) if(i==wanted) return n;
    return -1;
}
static int tree_add(HWND w,HTREEITEM parent,PCWSTR s) {
    TVINSERTSTRUCTW in={.hParent=parent?parent:TVI_ROOT,.hInsertAfter=TVI_LAST}; in.item.mask=TVIF_TEXT; in.item.pszText=(wchar_t *)s;
    HTREEITEM i=(HTREEITEM)SendMessageW(w,TVM_INSERTITEMW,0,(LPARAM)&in); InvalidateRect(w,NULL,FALSE); return i?tree_index(w,i):-1;
}
/* Each > in front moves the item one level below the last one. */
static int tree_append(HWND w,PCWSTR s) {
    HTREEITEM parent=NULL,i=TreeView_GetRoot(w);
    for(;*s=='>';s++) {
        for(HTREEITEM n;i && (n=TreeView_GetNextSibling(w,i))!=NULL;) i=n;
        if(!i) continue;
        parent=i; i=TreeView_GetChild(w,i);
    }
    return tree_add(w,parent,s);
}
static void tree_words(HWND w,HTREEITEM i,wchar_t *s,int n) {
    TVITEMW item={.mask=TVIF_TEXT,.hItem=i,.pszText=s,.cchTextMax=n}; *s=0; SendMessageW(w,TVM_GETITEMW,0,(LPARAM)&item);
}
static int tree_expand(HWND w,int at,int on) {
    HTREEITEM i=at<0?TreeView_GetRoot(w):tree_at(w,at); if(!i) return 0;
    do { TreeView_Expand(w,i,on?TVE_EXPAND:TVE_COLLAPSE); i=at<0?tree_next(w,i):NULL; } while(i);
    return 1;
}
static LRESULT list_message(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    int i=(int)wp,n=ListView_GetItemCount(w),ok=i>=0 && i<n;
    switch(msg) {
    case LB_ADDSTRING: return add_row(w,(PCWSTR)lp);
    case LB_DELETESTRING: return ok && ListView_DeleteItem(w,i)?n-1:LB_ERR;
    case LB_RESETCONTENT: ListView_DeleteAllItems(w); return 0;
    case LB_GETCOUNT: return n;
    case LB_GETCURSEL: return ListView_GetNextItem(w,-1,LVNI_SELECTED);
    case LB_GETSEL: return ok?ListView_GetItemState(w,i,LVIS_SELECTED)!=0:LB_ERR;
    case LB_SETCURSEL:
        ListView_SetItemState(w,-1,0,LVIS_SELECTED);
        if(!ok) return LB_ERR;
        ListView_SetItemState(w,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED); ListView_EnsureVisible(w,i,FALSE); return i;
    case LB_SETSEL:
        if((int)lp>=n) return LB_ERR;
        ListView_SetItemState(w,(int)lp,wp?LVIS_SELECTED:0,LVIS_SELECTED); return 0;
    case LB_GETTEXTLEN: case LB_GETTEXT: {
        wchar_t *s=ok?row_words(w,i):NULL; if(!s) return LB_ERR;
        LRESULT size=(LRESULT)wcslen(s); if(msg==LB_GETTEXT) wcscpy((wchar_t *)lp,s);
        free(s); return size;
    }
    case VCM_GETCELL: case VCM_SETCELL: {
        Cell *c=(Cell *)lp; if(c->row<0 || c->row>=n || c->column<0 || c->column>=columns(w)) return 0;
        if(msg==VCM_GETCELL) cell_text(w,c->row,c->column,c->text,c->size); else put_cell(w,c->row,c->column,c->value);
        return 1;
    }
    }
    return 0;
}
static LRESULT tree_message(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    HTREEITEM i=NULL; wchar_t s[CELL];
    if(msg==LB_DELETESTRING || msg==LB_SETCURSEL || msg==LB_GETTEXTLEN || msg==LB_GETTEXT || msg==LB_GETSEL) i=tree_at(w,(int)wp);
    switch(msg) {
    case LB_ADDSTRING: return tree_append(w,(PCWSTR)lp);
    case VCM_ADDCHILD: i=tree_at(w,(int)wp); return i?tree_add(w,i,(PCWSTR)lp):-1;
    case VCM_EXPAND: return tree_expand(w,(int)wp,(int)lp);
    case LB_DELETESTRING: return i && TreeView_DeleteItem(w,i)?0:LB_ERR;
    case LB_RESETCONTENT: TreeView_DeleteAllItems(w); return 0;
    case LB_GETCOUNT: return TreeView_GetCount(w);
    case LB_GETCURSEL: i=TreeView_GetSelection(w); return i?tree_index(w,i):LB_ERR;
    case LB_GETSEL: return i?i==TreeView_GetSelection(w):LB_ERR;
    case LB_SETCURSEL: TreeView_SelectItem(w,i); return i?(LRESULT)wp:LB_ERR;
    case LB_GETTEXTLEN: case LB_GETTEXT:
        if(!i) return LB_ERR;
        tree_words(w,i,s,CELL); if(msg==LB_GETTEXT) wcscpy((wchar_t *)lp,s);
        return (LRESULT)wcslen(s);
    case VCM_GETCELL: case VCM_SETCELL: {
        Cell *c=(Cell *)lp; i=c->column?NULL:tree_at(w,c->row); if(!i) return 0;
        if(msg==VCM_GETCELL) { tree_words(w,i,c->text,c->size); return 1; }
        TVITEMW item={.mask=TVIF_TEXT,.hItem=i,.pszText=(wchar_t *)c->value}; return SendMessageW(w,TVM_SETITEMW,0,(LPARAM)&item);
    }
    }
    return 0;
}

/* ---- rich text */
typedef struct { char *bytes; size_t size,at; } Stream;
static DWORD CALLBACK stream_in(DWORD_PTR cookie,BYTE *to,LONG room,LONG *done) {
    Stream *s=(Stream *)cookie; size_t n=min((size_t)room,s->size-s->at);
    memcpy(to,s->bytes+s->at,n); s->at+=n; *done=(LONG)n; return 0;
}
static DWORD CALLBACK stream_out(DWORD_PTR cookie,BYTE *from,LONG count,LONG *done) {
    Stream *s=(Stream *)cookie; char *more=realloc(s->bytes,s->size+(size_t)count+1);
    if(!more) return 1;
    s->bytes=more; memcpy(more+s->size,from,(size_t)count); s->size+=(size_t)count; more[s->size]=0; *done=count; return 0;
}
/* Exchange one color of the color table. Returns a new text. */
static char *recolor(const char *s,size_t *size,COLORREF from,COLORREF to) {
    char a[48],b[48]; sprintf(a,"\\red%d\\green%d\\blue%d;",GetRValue(from),GetGValue(from),GetBValue(from)); sprintf(b,"\\red%d\\green%d\\blue%d;",GetRValue(to),GetGValue(to),GetBValue(to));
    const char *table=strstr(s,"{\\colortbl"),*end=table?strchr(table,'}'):NULL,*hit=table?strstr(table,a):NULL;
    if(!hit || hit>end) return NULL;
    size_t head=(size_t)(hit-s),skip=strlen(a),put=strlen(b); char *out=malloc(*size-skip+put+1); if(!out) return NULL;
    memcpy(out,s,head); memcpy(out+head,b,put); memcpy(out+head+put,hit+skip,*size-head-skip+1); *size+=put-skip; return out;
}
static char *rich_text(HWND w,size_t *size) {
    Stream s={0}; EDITSTREAM e={(DWORD_PTR)&s,0,stream_out}; SendMessageW(w,EM_STREAMOUT,SF_RTF,(LPARAM)&e);
    if(e.dwError) { free(s.bytes); return NULL; }
    *size=s.size; return s.bytes;
}
static void rich_ink(HWND w,COLORREF c,WPARAM scope) {
    CHARFORMAT2W f={0}; f.cbSize=sizeof f; f.dwMask=CFM_COLOR; f.crTextColor=c; SendMessageW(w,EM_SETCHARFORMAT,scope,(LPARAM)&f);
}
static int rich_put(HWND w,char *bytes,size_t size,int rtf) {
    Stream s={bytes,size,0}; EDITSTREAM e={(DWORD_PTR)&s,0,stream_in};
    quiet++; SendMessageW(w,EM_STREAMIN,rtf?SF_RTF:(CP_UTF8<<16)|SF_USECODEPAGE|SF_TEXT,(LPARAM)&e); quiet--; return !e.dwError;
}
/* Text without a color of its own would stay black on a dark page. */
static void rich_visible(HWND w,COLORREF c) {
    CHARRANGE old; POINT scroll; int n=GetWindowTextLengthW(w),at=0; GETTEXTLENGTHEX all={GTL_NUMCHARS,1200}; n=(int)SendMessageW(w,EM_GETTEXTLENGTHEX,(WPARAM)&all,0);
    SendMessageW(w,EM_EXGETSEL,0,(LPARAM)&old); SendMessageW(w,EM_GETSCROLLPOS,0,(LPARAM)&scroll); SendMessageW(w,WM_SETREDRAW,FALSE,0);
    while(at<n) {
        /* Find the longest stretch from here with one color. */
        int good=at+1,step=n-at; CHARFORMAT2W f={0}; f.cbSize=sizeof f;
        while(step>0) {
            CHARRANGE r={at,min(n,good+step)}; SendMessageW(w,EM_EXSETSEL,0,(LPARAM)&r); f.dwMask=CFM_COLOR; SendMessageW(w,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
            if(f.dwMask&CFM_COLOR && good<n) good=r.cpMax; else if(good>=n) break;
            step/=2;
        }
        CHARRANGE r={at,good}; SendMessageW(w,EM_EXSETSEL,0,(LPARAM)&r); f.dwMask=CFM_COLOR; SendMessageW(w,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
        if((f.dwEffects&CFE_AUTOCOLOR) || !f.crTextColor) rich_ink(w,c,SCF_SELECTION);
        at=good;
    }
    SendMessageW(w,EM_EXSETSEL,0,(LPARAM)&old); SendMessageW(w,EM_SETSCROLLPOS,0,(LPARAM)&scroll); SendMessageW(w,WM_SETREDRAW,TRUE,0); InvalidateRect(w,NULL,TRUE);
}
static int rich_load(HWND w,const W *d,PCWSTR path) {
    FILE *f=_wfopen(path,L"rb"); if(!f) return 0;
    LRESULT mask=SendMessageW(w,EM_SETEVENTMASK,0,0);
    fseek(f,0,SEEK_END); long n=ftell(f); rewind(f); char *s=n>=0?malloc((size_t)n+1):NULL; int ok=s!=NULL;
    if(s) { size_t got=fread(s,1,(size_t)n,f); s[got]=0; char *at=s; int rtf=got>4 && !memcmp(s,"{\\rtf",5); if(got>2 && !memcmp(s,"\xEF\xBB\xBF",3)) { at+=3; got-=3; }
        ok=rich_put(w,at,got,rtf); free(s); }
    fclose(f);
    if(ok) { rich_visible(w,d->ink); rich_ink(w,d->ink,SCF_DEFAULT); }
    SendMessageW(w,EM_SETEVENTMASK,0,mask); return ok;
}
static int rich_save(HWND w,const W *d,PCWSTR path) {
    size_t n=wcslen(path),size=0; char *bytes=NULL;
    if(n>4 && !_wcsicmp(path+n-4,L".rtf")) {
        /* On paper and in other programs the text is black, not white. */
        bytes=rich_text(w,&size); char *black=bytes?recolor(bytes,&size,d->ink,RGB(0,0,0)):NULL; if(black) { free(bytes); bytes=black; }
    } else {
        int length=GetWindowTextLengthW(w); wchar_t *s=malloc(((size_t)length+1)*sizeof *s);
        if(s) { GetWindowTextW(w,s,length+1); int room=WideCharToMultiByte(CP_UTF8,0,s,-1,NULL,0,NULL,NULL); bytes=malloc((size_t)room); if(bytes) { WideCharToMultiByte(CP_UTF8,0,s,-1,bytes,room,NULL,NULL); size=(size_t)room-1; } free(s); }
    }
    if(!bytes) return 0;
    FILE *f=_wfopen(path,L"wb"); int ok=f && fwrite(bytes,1,size,f)==size; if(f && fclose(f)) ok=0;
    free(bytes); return ok;
}
static int rich_format(HWND w,const W *d,PCWSTR command) {
    static const struct { PCWSTR word; DWORD bit; } styles[]={{L"bold",CFE_BOLD},{L"italic",CFE_ITALIC},{L"underline",CFE_UNDERLINE},{L"strikeout",CFE_STRIKEOUT}};
    CHARFORMAT2W f={0}; PARAFORMAT2 p={0}; unsigned v; f.cbSize=sizeof f; p.cbSize=sizeof p;
    for(int i=0;i<4;i++) if(!_wcsicmp(command,styles[i].word)) {
        SendMessageW(w,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&f); int on=(f.dwMask&styles[i].bit) && (f.dwEffects&styles[i].bit);
        f.dwMask=styles[i].bit; f.dwEffects=on?0:styles[i].bit; return (int)SendMessageW(w,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
    }
    if(!_wcsicmp(command,L"plain")) { f.dwMask=CFM_BOLD|CFM_ITALIC|CFM_UNDERLINE|CFM_STRIKEOUT|CFM_COLOR; f.crTextColor=d->ink; }
    else if(swscanf(command,L"size %u",&v)==1 && v>=6 && v<=200) { f.dwMask=CFM_SIZE; f.yHeight=(LONG)v*15; }
    else if(swscanf(command,L"color #%6x",&v)==1) { f.dwMask=CFM_COLOR; f.crTextColor=RGB(v>>16&255,v>>8&255,v&255); }
    if(f.dwMask) return (int)SendMessageW(w,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
    p.dwMask=PFM_ALIGNMENT; p.wAlignment=!_wcsicmp(command,L"left")?PFA_LEFT:!_wcsicmp(command,L"center")?PFA_CENTER:!_wcsicmp(command,L"right")?PFA_RIGHT:0;
    if(!_wcsicmp(command,L"bullets")) {
        SendMessageW(w,EM_GETPARAFORMAT,0,(LPARAM)&p); int on=p.wNumbering==PFN_BULLET;
        p.dwMask=PFM_NUMBERING|PFM_OFFSET; p.wNumbering=on?0:PFN_BULLET; p.dxOffset=on?0:300;
    } else if(!p.wAlignment) return 0;
    return (int)SendMessageW(w,EM_SETPARAFORMAT,0,(LPARAM)&p);
}

/* The controls of Windows answer the same messages as the drawn ones. */
static LRESULT CALLBACK native_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR unused) {
    W *d=data(w); (void)unused;
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(w,native_proc,id); RemovePropW(w,L"VCWidget"); free(d); return DefSubclassProc(w,msg,wp,lp); }
    if(!d) return DefSubclassProc(w,msg,wp,lp);
    if(d->kind!=W_RICH && ((msg>=LB_ADDSTRING && msg<=LB_GETCOUNT) || msg==LB_DELETESTRING || msg==LB_RESETCONTENT || (msg>=VCM_GETCELL && msg<=VCM_EXPAND))) {
        quiet++; LRESULT r=d->kind==W_LIST?list_message(w,msg,wp,lp):tree_message(w,msg,wp,lp); quiet--; return r;
    }
    if(d->kind==W_RICH && msg==VCM_RICHLOAD) return rich_load(w,d,(PCWSTR)lp);
    if(d->kind==W_RICH && msg==VCM_RICHSAVE) return rich_save(w,d,(PCWSTR)lp);
    if(d->kind==W_RICH && msg==VCM_RICHFORMAT) return rich_format(w,d,(PCWSTR)lp);
    if(msg==VCM_CHANGED) { d->pending=0; tell(w,BN_CLICKED); return 0; }
    if(msg==WM_SETTEXT && d->kind==W_RICH) {
        LRESULT r=DefSubclassProc(w,msg,wp,lp),mask=SendMessageW(w,EM_SETEVENTMASK,0,0);
        rich_ink(w,d->ink,SCF_DEFAULT); rich_ink(w,d->ink,SCF_ALL); SendMessageW(w,EM_SETEVENTMASK,0,mask); return r;
    }
    if(msg==WM_NCPAINT && !d->look.contrast) {
        LRESULT r=DefSubclassProc(w,msg,wp,lp); RECT b; GetWindowRect(w,&b); OffsetRect(&b,-b.left,-b.top);
        HDC dc=GetWindowDC(w); SetDCBrushColor(dc,GetFocus()==w?d->look.accent:edge(d)); FrameRect(dc,&b,GetStockObject(DC_BRUSH)); ReleaseDC(w,dc); return r;
    }
    LRESULT mask=d->kind==W_RICH && msg==WM_SETFONT?SendMessageW(w,EM_SETEVENTMASK,0,0):0,r=DefSubclassProc(w,msg,wp,lp);
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS) RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_FRAME);
    if(msg==WM_ENABLE) { Look look=d->look; vc_widget_look(w,&look); }
    if(msg==WM_SETFONT) {
        d->font=(HFONT)wp; int now=(int)GetDpiForWindow(w);
        if(d->kind==W_LIST) {
            if(now!=d->dpi) for(int i=columns(w);i--;) ListView_SetColumnWidth(w,i,MulDiv(ListView_GetColumnWidth(w,i),now,d->dpi));
            d->dpi=now; SendMessageW(ListView_GetHeader(w),WM_SETFONT,wp,0);
        }
        if(d->kind==W_TREE) TreeView_SetItemHeight(w,text_height(w,d)+dp(w,6));
        if(d->kind==W_RICH) { rich_ink(w,d->ink,SCF_ALL); SendMessageW(w,EM_SETEVENTMASK,0,mask); SendMessageW(w,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(dp(w,7),dp(w,7))); }
    }
    return r;
}
/* "Name:180|Size:80". Columns without a number share the rest. */
static void add_columns(HWND w,PCWSTR text) {
    wchar_t s[200],*ctx,*p; int fixed=0,open=0,at=0; RECT r; SetWindowPos(w,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    GetWindowRect(w,&r); int room=(int)(INT_PTR)GetPropW(w,L"VCWidth"); if(!room) room=MulDiv(r.right-r.left,96,(int)GetDpiForWindow(w));
    for(int pass=0;pass<2;pass++) {
        lstrcpynW(s,text && *text?text:L" ",200);
        for(p=wcstok_s(s,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx)) {
            wchar_t *colon=wcsrchr(p,':'); int n=colon && iswdigit(colon[1])?_wtoi(colon+1):0;
            if(!pass) { if(n) fixed+=n; else open++; continue; }
            if(n) *colon=0; else n=max(40,(room-22-fixed)/max(1,open));
            LVCOLUMNW c={.mask=LVCF_TEXT|LVCF_WIDTH,.cx=dp(w,n),.pszText=p}; SendMessageW(w,LVM_INSERTCOLUMNW,(WPARAM)at++,(LPARAM)&c);
        }
    }
}
void vc_widget_open(HWND w,const WidgetInfo *info) {
    W *d=calloc(1,sizeof *d); if(!d) return;
    wchar_t *copy=_wcsdup(info->text?info->text:L""),*ctx,*p;
    d->kind=info->kind; d->low=info->low; d->high=max(info->low,info->high?info->high:100); d->step=max(1,info->step); d->jump=info->jump?info->jump:10;
    d->align=info->align; d->show=info->show; d->busy=info->busy; d->sortable=info->sortable; d->link=info->link; d->cue=info->cue; d->dpi=(int)GetDpiForWindow(w);
    if(d->kind==W_TABS) d->hot=-1;
    quiet++;
    if(d->kind==W_LIST || d->kind==W_TREE || d->kind==W_RICH) { SetPropW(w,L"VCWidget",d); SetWindowSubclass(w,native_proc,9,0); }
    if(d->kind==W_RICH) {
        SetWindowLongPtrW(w,GWL_EXSTYLE,GetWindowLongPtrW(w,GWL_EXSTYLE)&~WS_EX_CLIENTEDGE); SetWindowPos(w,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    }
    if(d->kind==W_LIST) {
        ListView_SetExtendedListViewStyle(w,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
        add_columns(w,info->columns); SetWindowSubclass(ListView_GetHeader(w),heading_proc,9,0);
    }
    if(copy) {
        if(d->kind==W_TABS || d->kind==W_STATUS || d->kind==W_LIST || d->kind==W_TREE) for(p=wcstok_s(copy,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx)) {
            if(d->kind==W_LIST) for(wchar_t *c=p;*c;c++) if(*c==';') *c='\t';
            if(d->kind==W_TREE) tree_append(w,p); else if(d->kind==W_LIST) add_row(w,p); else insert(d,p);
        }
        if(d->kind==W_DATE || d->kind==W_CALENDAR) { d->date=*copy?read_date(copy):today(); d->page=month_start(d->date?d->date:today()); }
        else d->value=bounded(d,_wtoi(copy));
        free(copy);
    }
    if(d->kind==W_TABS) d->at=max(0,min(info->pick-1,d->count-1));
    if(d->kind==W_TREE && info->show) tree_expand(w,-1,1);
    if(d->kind==W_TREE) TreeView_SelectItem(w,tree_at(w,info->pick-1));
    if(d->kind==W_LIST && info->pick) list_message(w,LB_SETCURSEL,(WPARAM)(info->pick-1),0);
    if(d->kind==W_NUMBER) {
        d->edit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL|(d->align==2?ES_CENTER:d->align==3?ES_RIGHT:0),0,0,1,1,w,(HMENU)1,GetModuleHandleW(NULL),NULL);
        SendMessageW(d->edit,EM_SETLIMITTEXT,11,0); SetWindowSubclass(d->edit,number_edit,9,0); write_number(d);
    }
    if(d->kind<W_LIST || d->kind>W_RICH) SetPropW(w,L"VCWidget",d);
    if(d->busy) SetTimer(w,TICK,30,NULL);
    quiet--;
}
void vc_widget_look(HWND w,const Look *look) {
    W *d=data(w); if(!d) return;
    COLORREF before=d->ink; d->look=*look; d->ink=look->fg;
    COLORREF text=list_ink(w,d),back=behind(w,d,IsWindowEnabled(w)?look->field:look->bg);
    if(d->kind==W_LIST || d->kind==W_TREE || d->kind==W_RICH) SetWindowTheme(w,look->dark?L"DarkMode_Explorer":L"Explorer",NULL);
    quiet++;
    if(d->kind==W_LIST) { ListView_SetBkColor(w,back); ListView_SetTextBkColor(w,back); ListView_SetTextColor(w,text); HWND tip=ListView_GetToolTips(w); if(tip) SetWindowTheme(tip,look->dark?L"DarkMode_Explorer":NULL,NULL); }
    if(d->kind==W_TREE) { TreeView_SetBkColor(w,back); TreeView_SetTextColor(w,text); TreeView_SetLineColor(w,edge(d)); }
    if(d->kind==W_RICH) {
        LRESULT mask=SendMessageW(w,EM_SETEVENTMASK,0,0); SendMessageW(w,EM_SETBKGNDCOLOR,0,look->field);
        if(before!=look->fg) {
            /* Only text in the old theme color changes. Chosen colors stay. */
            size_t size=0; char *bytes=rich_text(w,&size),*next=bytes?recolor(bytes,&size,before,look->fg):NULL;
            if(next) rich_put(w,next,size,1); else if(!GetWindowTextLengthW(w) || !before) rich_ink(w,look->fg,SCF_ALL);
            rich_ink(w,look->fg,SCF_DEFAULT); free(next); free(bytes);
        }
        SendMessageW(w,EM_SETEVENTMASK,0,mask);
    }
    quiet--; InvalidateRect(w,NULL,TRUE);
}
/* Rows are painted here, because the Windows theme keeps its own gray for
   the chosen one and ignores every color it is given. */
static void paint_row(HWND w,const W *d,HDC dc,int row) {
    RECT r,all; wchar_t s[CELL]; int on=ListView_GetItemState(w,row,LVIS_SELECTED)!=0,n=columns(w),saved=SaveDC(dc);
    GetClientRect(w,&all); ListView_GetItemRect(w,row,&r,LVIR_BOUNDS); all.top=r.top; all.bottom=r.bottom;
    SelectObject(dc,d->font?d->font:GetStockObject(DEFAULT_GUI_FONT)); SetBkMode(dc,TRANSPARENT);
    fill(dc,0,all.top,all.right,all.bottom-all.top,on?chosen(d):behind(w,d,IsWindowEnabled(w)?d->look.field:d->look.bg));
    for(int i=0,left=r.left;i<n;i++) {
        int width=ListView_GetColumnWidth(w,i); RECT c={left+dp(w,7),r.top,left+width-dp(w,5),r.bottom}; left+=width;
        cell_text(w,row,i,s,CELL); words(dc,s,c,on?chosen_ink(d):list_ink(w,d),DT_LEFT);
    }
    RestoreDC(dc,saved);
}
static void paint_branch(HWND w,const W *d,HDC dc,HTREEITEM i) {
    RECT r,all; wchar_t s[CELL]; int on=i==TreeView_GetSelection(w),saved=SaveDC(dc);
    TVITEMW item={.mask=TVIF_STATE|TVIF_CHILDREN,.hItem=i,.stateMask=TVIS_EXPANDED}; SendMessageW(w,TVM_GETITEMW,0,(LPARAM)&item);
    if(!TreeView_GetItemRect(w,i,&r,TRUE)) { RestoreDC(dc,saved); return; }
    GetClientRect(w,&all); COLORREF tone=on?chosen_ink(d):list_ink(w,d);
    SelectObject(dc,d->font?d->font:GetStockObject(DEFAULT_GUI_FONT)); SetBkMode(dc,TRANSPARENT);
    fill(dc,0,r.top,all.right,r.bottom-r.top,on?chosen(d):behind(w,d,IsWindowEnabled(w)?d->look.field:d->look.bg));
    if(TreeView_GetChild(w,i)) arrow(dc,r.left-dp(w,8),(r.top+r.bottom)/2,dp(w,4),item.state&TVIS_EXPANDED?0:3,tone);
    r.left+=dp(w,3); r.right=all.right; tree_words(w,i,s,CELL); words(dc,s,r,tone,DT_LEFT); RestoreDC(dc,saved);
}
int vc_widget_notify(NMHDR *n,LRESULT *out) {
    W *d=data(n->hwndFrom); if(!d || (d->kind!=W_LIST && d->kind!=W_TREE)) return -1;
    if(n->code==NM_CUSTOMDRAW) {
        NMCUSTOMDRAW *c=(NMCUSTOMDRAW *)n;
        if(c->dwDrawStage==CDDS_PREPAINT) *out=CDRF_NOTIFYITEMDRAW;
        if(c->dwDrawStage!=CDDS_ITEMPREPAINT) return -1;
        if(d->kind==W_LIST) paint_row(n->hwndFrom,d,c->hdc,(int)c->dwItemSpec); else paint_branch(n->hwndFrom,d,c->hdc,(HTREEITEM)c->dwItemSpec);
        *out=CDRF_SKIPDEFAULT; return -1;
    }
    switch(n->code) {
    case LVN_ITEMCHANGED: {
        const NMLISTVIEW *l=(const NMLISTVIEW *)n;
        /* Moving the selection reports two changes. They make one event. */
        if(!quiet && !d->pending && (l->uChanged&LVIF_STATE) && ((l->uNewState^l->uOldState)&LVIS_SELECTED)) { d->pending=1; PostMessageW(n->hwndFrom,VCM_CHANGED,0,0); }
        return -1;
    }
    case LVN_COLUMNCLICK:
        if(d->sortable) {
            int column=((const NMLISTVIEW *)n)->iSubItem+1; d->descending=d->column==column && !d->descending; d->column=column;
            SendMessageW(n->hwndFrom,LVM_SORTITEMSEX,(WPARAM)n->hwndFrom,(LPARAM)compare_rows); InvalidateRect(ListView_GetHeader(n->hwndFrom),NULL,FALSE);
        }
        return -1;
    case TVN_SELCHANGEDW: return quiet?-1:BN_CLICKED;
    case NM_DBLCLK: return BN_DBLCLK;
    case NM_SETFOCUS: return BN_SETFOCUS;
    case NM_KILLFOCUS: return BN_KILLFOCUS;
    }
    return -1;
}
void vc_widget_class(void) {
    static int done; if(done++) return;
    INITCOMMONCONTROLSEX all={sizeof all,ICC_LISTVIEW_CLASSES|ICC_TREEVIEW_CLASSES}; InitCommonControlsEx(&all);
    WNDCLASSW c={0}; c.style=CS_DBLCLKS; c.lpfnWndProc=widget_proc; c.hInstance=GetModuleHandleW(NULL); c.hCursor=LoadCursorW(NULL,IDC_ARROW);
    c.lpszClassName=L"VisualC.Widget"; RegisterClassW(&c);
    c.style|=CS_DROPSHADOW; c.lpszClassName=L"VisualC.Popup"; RegisterClassW(&c);
}
