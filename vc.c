/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* The functions behind vc.h. Added to a program only when its source
   includes that header. */
#define UNICODE
#define _CRT_SECURE_NO_WARNINGS
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <oleauto.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <math.h>
#include <float.h>
#include <limits.h>
#include "widgets.h"
#include "vc.h"

/* Temporary text belongs to the running event handler. The message loop
   calls vc_idle between events. Nested loops, such as the one inside
   MsgBox, never do, so the handler that opened them keeps its text. */
extern void (*vc_idle)(void);
int vc_key_event(HWND,const MSG *);
typedef struct Scrap { struct Scrap *next; } Scrap;
static __declspec(thread) Scrap *scraps;
static void release(void) {
    while(scraps) { Scrap *next=scraps->next; free(scraps); scraps=next; }
}
static void *scrap(size_t bytes) {
    Scrap *s=bytes<SIZE_MAX/2?malloc(sizeof *s+bytes):NULL;
    if(!s) FatalAppExitW(0,L"This program ran out of memory.");
    s->next=scraps; scraps=s;
    vc_idle=release;
    return s+1;
}
static wchar_t *fresh(size_t n) {
    wchar_t *s=scrap((n+1)*sizeof *s);
    s[0]=s[n]=0; return s;
}
static String keep(String s,size_t n) {
    wchar_t *copy=fresh(n);
    wmemcpy(copy,s,n); return copy;
}
/* A missing text counts as an empty one everywhere. */
static String some(String s) { return s?s:L""; }
static size_t length(String s) { return s?wcslen(s):0; }

static String caption(void) {
    static wchar_t name[MAX_PATH];
    HWND owner=GetActiveWindow();
    if(owner && GetWindowTextW(owner,name,MAX_PATH)) return name;
    wchar_t path[MAX_PATH]=L"";
    GetModuleFileNameW(NULL,path,MAX_PATH-1);
    wchar_t *slash=wcsrchr(path,'\\'),*dot=wcsrchr(path,'.');
    if(dot) *dot=0;
    wcscpy(name,slash?slash+1:path); return name;
}
int vc_box(HWND,const wchar_t *,const wchar_t *,UINT,const wchar_t *,wchar_t **);
int vc_msgbox3(String text,int buttons,String title) {
    return vc_box(GetActiveWindow(),some(text),length(title)?title:caption(),(UINT)buttons,NULL,NULL);
}
int vc_msgbox2(String text,int buttons) { return vc_msgbox3(text,buttons,NULL); }
int vc_msgbox1(String text) { return vc_msgbox3(text,vcOKOnly,NULL); }
static int cancelledInput;
int InputCancelled(void) { return cancelledInput; }
String vc_inputbox3(String prompt,String title,String start) {
    wchar_t *answer=NULL; String result=L"";
    cancelledInput=vc_box(GetActiveWindow(),some(prompt),length(title)?title:caption(),MB_OKCANCEL,some(start),&answer)!=IDOK;
    if(answer) { result=keep(answer,wcslen(answer)); free(answer); }
    return result;
}
String vc_inputbox2(String prompt,String title) { return vc_inputbox3(prompt,title,NULL); }
String vc_inputbox1(String prompt) { return vc_inputbox3(prompt,NULL,NULL); }

/* Filters use bars, for example L"Text files|*.txt|All files|*.*". */
static String pick(String filter,String name,int save) {
    wchar_t parts[1024]={0},*path=fresh(32767);
    lstrcpynW(parts,length(filter)?filter:L"All files|*.*",1022);
    for(wchar_t *p=parts;*p;p++) if(*p=='|') *p=0;
    if(save && name) lstrcpynW(path,name,32767);
    OPENFILENAMEW d={sizeof d};
    d.hwndOwner=GetActiveWindow(); d.lpstrFilter=parts; d.lpstrFile=path; d.nMaxFile=32767;
    d.Flags=OFN_NOCHANGEDIR|OFN_HIDEREADONLY|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    wchar_t *first=parts+wcslen(parts)+1,ext[16]=L"";
    if(!wcsncmp(first,L"*.",2) && first[2]!='*') {
        lstrcpynW(ext,first+2,16); ext[wcscspn(ext,L";")]=0; d.lpstrDefExt=ext;
    }
    return (save?GetSaveFileNameW(&d):GetOpenFileNameW(&d))?path:L"";
}
String ShowOpen(String filter) { return pick(filter,NULL,0); }
String ShowSave(String filter,String name) { return pick(filter,name,1); }
String ShowFolder(String title) {
    IFileOpenDialog *d=NULL; IShellItem *item=NULL; wchar_t *path=NULL; String result=L""; DWORD options=0;
    if(FAILED(CoCreateInstance(&CLSID_FileOpenDialog,NULL,CLSCTX_INPROC_SERVER,&IID_IFileOpenDialog,(void **)&d))) return result;
    IFileOpenDialog_GetOptions(d,&options);
    IFileOpenDialog_SetOptions(d,options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);
    if(length(title)) IFileOpenDialog_SetTitle(d,title);
    if(SUCCEEDED(IFileOpenDialog_Show(d,GetActiveWindow())) && SUCCEEDED(IFileOpenDialog_GetResult(d,&item)) &&
       SUCCEEDED(IShellItem_GetDisplayName(item,SIGDN_FILESYSPATH,&path))) { result=keep(path,wcslen(path)); CoTaskMemFree(path); }
    if(item) IShellItem_Release(item);
    IFileOpenDialog_Release(d); return result;
}
int ShowColor(int start) {
    static COLORREF custom[16];
    CHOOSECOLORW d={sizeof d};
    d.hwndOwner=GetActiveWindow(); d.lpCustColors=custom; d.Flags=CC_FULLOPEN|CC_RGBINIT;
    d.rgbResult=RGB(start>>16&255,start>>8&255,start&255);
    if(!ChooseColorW(&d)) return -1;
    return GetRValue(d.rgbResult)<<16|GetGValue(d.rgbResult)<<8|GetBValue(d.rgbResult);
}
void SoundBeep(void) { MessageBeep(MB_OK); }
extern int vc_look; /* box.inc */
int PopupMenu(String items) {
    HWND w=GetActiveWindow(); HMENU menu=w?CreatePopupMenu():NULL; const wchar_t *p=some(items); int n=0; POINT at;
    if(!menu) return 0;
    for(;;) {
        size_t k=wcscspn(p,L"|"); wchar_t name[200]; swprintf_s(name,200,L"%.*ls",(int)min(k,199),p);
        if(!wcscmp(name,L"-")) AppendMenuW(menu,MF_SEPARATOR,0,NULL); else AppendMenuW(menu,MF_STRING,(UINT_PTR)++n,name);
        if(!p[k]) break;
        p+=k+1;
    }
    /* Ordinal 135 lets menus follow the dark look of the program. */
    HMODULE theme=GetModuleHandleW(L"uxtheme.dll"); int (WINAPI *mode)(int)=theme?(int (WINAPI *)(int))(void *)GetProcAddress(theme,MAKEINTRESOURCEA(135)):NULL;
    void (WINAPI *flush)(void)=theme?(void (WINAPI *)(void))(void *)GetProcAddress(theme,MAKEINTRESOURCEA(136)):NULL;
    if(mode) mode(vc_look==1?2:3);
    if(flush) flush();
    GetCursorPos(&at); n=(int)TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,at.x,at.y,0,w,NULL);
    DestroyMenu(menu); return n;
}

String Text(String format,...) {
    va_list args; int n;
    va_start(args,format); n=_vscwprintf(some(format),args); va_end(args);
    if(n<0) return L"";
    wchar_t *s=fresh((size_t)n);
    va_start(args,format); _vsnwprintf(s,(size_t)n+1,some(format),args); va_end(args);
    s[n]=0; return s;
}
String vc_concat(String first,...) {
    va_list args; size_t n=0;
    va_start(args,first);
    for(String s=first;s;s=va_arg(args,String)) n+=wcslen(s);
    va_end(args);
    wchar_t *out=fresh(n),*p=out;
    va_start(args,first);
    for(String s=first;s;s=va_arg(args,String)) { size_t k=wcslen(s); wmemcpy(p,s,k); p+=k; }
    va_end(args);
    return out;
}
int Len(String s) { return (int)length(s); }
String Left(String s,int n) { size_t all=length(s); return keep(some(s),n<0?0:min((size_t)n,all)); }
String Right(String s,int n) {
    size_t all=length(s),k=n<0?0:min((size_t)n,all);
    return keep(some(s)+all-k,k);
}
String vc_mid3(String s,int start,int n) {
    size_t all=length(s),from=start<1?0:(size_t)start-1;
    if(from>=all || n<1) return L"";
    return keep(s+from,min((size_t)n,all-from));
}
String vc_mid2(String s,int start) { return vc_mid3(s,start,INT_MAX); }
static String strip(String s,int front,int back) {
    s=some(s); size_t n=wcslen(s);
    while(back && n && iswspace(s[n-1])) n--;
    while(front && n && iswspace(*s)) { s++; n--; }
    return keep(s,n);
}
String Trim(String s) { return strip(s,1,1); }
String LTrim(String s) { return strip(s,1,0); }
String RTrim(String s) { return strip(s,0,1); }
String StrConv(String s,int conversion) {
    size_t n=length(s); wchar_t *out=(wchar_t *)keep(some(s),n);
    if(conversion==vcUpperCase) CharUpperBuffW(out,(DWORD)n);
    else CharLowerBuffW(out,(DWORD)n);
    if(conversion==vcProperCase) for(size_t i=0;i<n;i++)
        if(!i || !(iswalnum(out[i-1]) || out[i-1]=='\'')) CharUpperBuffW(out+i,1);
    return out;
}
String UCase(String s) { return StrConv(s,vcUpperCase); }
String LCase(String s) { return StrConv(s,vcLowerCase); }
int vc_instr4(int start,String s,String find,int compare) {
    size_t n=length(s),k=length(find),from=start<1?0:(size_t)start-1;
    for(size_t i=from;i+k<=n;i++)
        if(compare==vcTextCompare?CompareStringOrdinal(s+i,(int)k,some(find),(int)k,TRUE)==CSTR_EQUAL:!wmemcmp(s+i,some(find),k)) return (int)i+1;
    return 0;
}
int vc_instr3(int start,String s,String find) { return vc_instr4(start,s,find,vcBinaryCompare); }
int vc_instr2(String s,String find) { return vc_instr4(1,s,find,vcBinaryCompare); }
int InStrRev(String s,String find) {
    size_t n=length(s),k=length(find);
    if(k>n) return 0;
    for(size_t i=n-k+1;i--;) if(!wmemcmp(some(s)+i,some(find),k)) return (int)i+1;
    return 0;
}
String Replace(String s,String find,String with) {
    size_t n=length(s),k=length(find),w=length(with),hits=0;
    s=some(s);
    if(!k) return keep(s,n);
    for(String p=s;(p=wcsstr(p,find));p+=k) hits++;
    wchar_t *out=fresh(n-hits*k+hits*w),*to=out;
    for(String p;(p=wcsstr(s,find));s=p+k) {
        wmemcpy(to,s,(size_t)(p-s)); to+=p-s;
        if(w) wmemcpy(to,with,w);
        to+=w;
    }
    wcscpy(to,s); return out;
}
int vc_strcomp3(String a,String b,int compare) {
    int r=CompareStringOrdinal(some(a),-1,some(b),-1,compare==vcTextCompare);
    return r==CSTR_LESS_THAN?-1:r==CSTR_GREATER_THAN;
}
int vc_strcomp2(String a,String b) { return vc_strcomp3(a,b,vcBinaryCompare); }
String StrReverse(String s) {
    size_t n=length(s); wchar_t *out=fresh(n);
    for(size_t i=0;i<n;i++) out[i]=s[n-1-i];
    /* Keep the two halves of an emoji in order. */
    for(size_t i=0;i+1<n;i++) if(IS_LOW_SURROGATE(out[i]) && IS_HIGH_SURROGATE(out[i+1])) {
        wchar_t c=out[i]; out[i]=out[i+1]; out[i+1]=c; i++;
    }
    return out;
}
String Repeat(String s,int count) {
    size_t n=length(s),times=count<0?0:(size_t)count;
    wchar_t *out=fresh(n && times>SIZE_MAX/4/n?SIZE_MAX/4:n*times);
    for(size_t i=0;i<times && n;i++) wmemcpy(out+i*n,s,n);
    return out;
}
String Space(int count) { return Repeat(L" ",count); }
String Chr(int code) {
    wchar_t s[2]={(wchar_t)code};
    if(code<1 || code>0x10ffff) return L"";
    if(code<0x10000) return keep(s,1);
    code-=0x10000; s[0]=(wchar_t)(0xd800+(code>>10)); s[1]=(wchar_t)(0xdc00+(code&0x3ff));
    return keep(s,2);
}
int Asc(String s) {
    if(!length(s)) return 0;
    return IS_HIGH_SURROGATE(s[0]) && IS_LOW_SURROGATE(s[1])?0x10000+((s[0]-0xd800)<<10)+(s[1]-0xdc00):s[0];
}
String *vc_split3(String s,String separator,int *count) {
    size_t k=length(separator),n=1,i=0;
    s=some(s);
    if(!*s) n=0;
    else if(k) for(String p=s;(p=wcsstr(p,separator));p+=k) n++;
    String *parts=scrap((n+1)*sizeof *parts);
    for(;i<n;i++) {
        String end=k?wcsstr(s,separator):NULL;
        size_t len=end?(size_t)(end-s):wcslen(s);
        parts[i]=keep(s,len); s+=len+(end?k:0);
    }
    parts[n]=NULL;
    if(count) *count=(int)n;
    return parts;
}
String *vc_split2(String s,String separator) { return vc_split3(s,separator,NULL); }
String Join(String *parts,int count,String separator) {
    size_t n=0,k=length(separator);
    for(int i=0;i<count;i++) n+=length(parts[i])+(i?k:0);
    wchar_t *out=fresh(n),*p=out;
    for(int i=0;i<count;i++) {
        size_t len=length(parts[i]);
        if(i && k) { wmemcpy(p,separator,k); p+=k; }
        if(len) wmemcpy(p,parts[i],len);
        p+=len;
    }
    return out;
}
int vc_copy(wchar_t *target,size_t room,String s) {
    size_t n=length(s),fit=min(n,room-1);
    if(!room) return 0;
    if(n) wmemmove(target,s,fit);
    target[fit]=0; return fit==n;
}
String TextOf(UiControl c) {
    int n=GetWindowTextLengthW(c); wchar_t *s=fresh((size_t)max(0,n));
    GetWindowTextW(c,s,n+1); return s;
}
String ItemOf(UiControl c,int index) {
    static const PCWSTR lists[]={L"ListBox",L"VisualC.Widget",L"SysListView32",L"SysTreeView32"};
    wchar_t cls[32]=L""; GetClassNameW(c,cls,32);
    int combo=!_wcsicmp(cls,L"ComboBox"),known=combo;
    for(int i=0;i<4;i++) known|=!_wcsicmp(cls,lists[i]);
    LRESULT n=index<0 || !known?-1:SendMessageW(c,combo?CB_GETLBTEXTLEN:LB_GETTEXTLEN,(WPARAM)index,0);
    if(n<0) return L"";
    wchar_t *s=fresh((size_t)n);
    SendMessageW(c,combo?CB_GETLBTEXT:LB_GETTEXT,(WPARAM)index,(LPARAM)s); return s;
}
String CellOf(UiControl c,int row,int column) {
    wchar_t *s=fresh(1023); Cell cell={row,column,1024,s,NULL}; wchar_t cls[32]=L""; GetClassNameW(c,cls,32);
    if(_wcsicmp(cls,L"SysListView32")) return column?L"":ItemOf(c,row);
    SendMessageW(c,VCM_GETCELL,0,(LPARAM)&cell); return s;
}

/* Read one number. Returns its end, or NULL without digits. */
static String scan_number(String s,double *value) {
    String p=s; int digits=0;
    if(*p=='+' || *p=='-') p++;
    while(*p>='0' && *p<='9') { p++; digits++; }
    if(*p=='.') { p++; while(*p>='0' && *p<='9') { p++; digits++; } }
    if(!digits) return NULL;
    if(*p=='e' || *p=='E') {
        String q=p+1;
        if(*q=='+' || *q=='-') q++;
        if(*q>='0' && *q<='9') { while(*q>='0' && *q<='9') q++; p=q; }
    }
    /* The copy stops strtod from reading further than this grammar. */
    *value=wcstod(keep(s,(size_t)(p-s)),NULL);
    return p;
}
double Val(String s) {
    double v=0; s=some(s);
    while(iswspace(*s)) s++;
    if(*s=='&' && (s[1]=='H' || s[1]=='h')) return (double)(int)wcstoul(s+2,NULL,16);
    if(*s=='&' && (s[1]=='O' || s[1]=='o')) return (double)(int)wcstoul(s+2,NULL,8);
    return scan_number(s,&v)?v:0;
}
int IsNumeric(String s) {
    double v; s=Trim(s);
    String end=scan_number(s,&v);
    return end && !*end;
}
String CStr(double v) { return v==0?L"0":Text(L"%.15g",v); }
int CInt(double v) {
    v=vc_round2(v,0);
    return v!=v?0:v>=INT_MAX?INT_MAX:v<=INT_MIN?INT_MIN:(int)v;
}
String Hex(int v) { return Text(L"%X",(unsigned)v); }
String Oct(int v) { return Text(L"%o",(unsigned)v); }
double Abs(double v) { return fabs(v); }
int Sgn(double v) { return (v>0)-(v<0); }
double Sqr(double v) { return v<0?0:sqrt(v); }
double Int(double v) { return floor(v); }
double Fix(double v) { return trunc(v); }
/* Halves move away from zero. The tiny factor undoes binary noise, so
   1.005 becomes 1.01 as it would on paper. */
double vc_round2(double v,int digits) {
    double unit=pow(10,max(-300,min(digits,300))),s=fabs(v)*unit;
    if(!(s<1e15)) return v;
    s=floor(s*(1+4*DBL_EPSILON)+0.5)/unit;
    return v<0 && s!=0?-s:s;
}
double vc_round1(double v) { return vc_round2(v,0); }
static unsigned long long seed;
void Randomize(int value) {
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    seed=value?(unsigned long long)(unsigned)value:(unsigned long long)t.QuadPart^((unsigned long long)GetCurrentProcessId()<<40);
}
static unsigned long long random_bits(void) {
    if(!seed) Randomize(0);
    unsigned long long z=(seed+=0x9e3779b97f4a7c15ull);
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ull; z=(z^(z>>27))*0x94d049bb133111ebull;
    return z^(z>>31);
}
double Rnd(void) { return (double)(random_bits()>>11)/9007199254740992.0; }
int RandomInt(int low,int high) {
    if(low>high) { int t=low; low=high; high=t; }
    return (int)(low+(long long)(random_bits()%(unsigned long long)((long long)high-low+1)));
}

/* Calendar arithmetic counts days from 30 December 1899. */
typedef struct { int year,month,day,hour,minute,second; long long days; } Moment;
static long long day_number(long long y,int m,int d) {
    y-=m<=2;
    long long era=(y>=0?y:y-399)/400; unsigned of=(unsigned)(y-era*400);
    unsigned day=(153u*(unsigned)(m+(m>2?-3:9))+2)/5+(unsigned)d-1;
    return era*146097+(long long)(of*365+of/4-of/100+day)-719468+25569;
}
static Moment moment(Date value) {
    Moment r={0};
    if(!(fabs(value)<3e6)) value=0;
    long long total=(long long)floor(value*86400+0.5),days=total/86400,left=total%86400;
    if(left<0) { left+=86400; days--; }
    r.days=days; r.hour=(int)(left/3600); r.minute=(int)(left/60%60); r.second=(int)(left%60);
    long long z=days-25569+719468,era=(z>=0?z:z-146096)/146097;
    unsigned of=(unsigned)(z-era*146097),y=(of-of/1460+of/36524-of/146096)/365;
    unsigned doy=of-(365*y+y/4-y/100),mp=(5*doy+2)/153;
    r.day=(int)(doy-(153*mp+2)/5+1); r.month=(int)(mp<10?mp+3:mp-9);
    r.year=(int)(y+era*400+(r.month<=2)); return r;
}
Date DateSerial(int y,int m,int d) {
    long long months=(long long)y*12+m-1,year=months/12; int month=(int)(months%12);
    if(month<0) { month+=12; year--; }
    return (double)(day_number(year,month+1,1)+d-1);
}
Date TimeSerial(int h,int m,int s) { return (h*3600.0+m*60.0+s)/86400; }
static Date from_system(const SYSTEMTIME *t) {
    return DateSerial(t->wYear,t->wMonth,t->wDay)+TimeSerial(t->wHour,t->wMinute,t->wSecond);
}
Date Now(void) { SYSTEMTIME t; GetLocalTime(&t); return from_system(&t); }
Date Today(void) { return floor(Now()); }
Date TimeOfDay(void) { Date n=Now(); return n-floor(n); }
double Timer(void) {
    SYSTEMTIME t; GetLocalTime(&t);
    return t.wHour*3600.0+t.wMinute*60.0+t.wSecond+t.wMilliseconds/1000.0;
}
int IsDate(String s) { DATE d; return length(s) && SUCCEEDED(VarDateFromStr(s,LOCALE_USER_DEFAULT,0,&d)); }
Date DateValue(String s) {
    DATE d;
    return length(s) && SUCCEEDED(VarDateFromStr(s,LOCALE_USER_DEFAULT,0,&d))?d:0;
}
int Year(Date d) { return moment(d).year; }
int Month(Date d) { return moment(d).month; }
int Day(Date d) { return moment(d).day; }
int Hour(Date d) { return moment(d).hour; }
int Minute(Date d) { return moment(d).minute; }
int Second(Date d) { return moment(d).second; }
static int weekday(long long days) { int n=(int)((days+6)%7); return (n<0?n+7:n)+1; }
int Weekday(Date d) { return weekday(moment(d).days); }
static String locale(LCTYPE type) {
    wchar_t s[100]=L"";
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT,type,s,100); return keep(s,wcslen(s));
}
String MonthName(int m) { return m<1 || m>12?L"":locale((LCTYPE)(LOCALE_SMONTHNAME1+m-1)); }
/* Windows starts its list on Monday. */
String WeekdayName(int d) { return d<1 || d>7?L"":locale((LCTYPE)(LOCALE_SDAYNAME1+(d+5)%7)); }
/* yyyy year, q quarter, m month, ww week, d day, h hour, n minute, s second */
static int interval(String s) {
    static const wchar_t *const names[]={L"yyyy",L"q",L"m",L"ww",L"w",L"d",L"y",L"h",L"n",L"s"};
    for(int i=0;i<10;i++) if(!_wcsicmp(some(s),names[i])) return "yqmWwddhns"[i];
    return 0;
}
Date DateAdd(String unit,int count,Date d) {
    int k=interval(unit);
    if(k=='y' || k=='q' || k=='m') {
        Moment t=moment(d); long long months=(long long)count*(k=='y'?12:k=='q'?3:1)+t.month-1+(long long)t.year*12;
        if(months<0 || months>=120000) return d;
        int year=(int)(months/12),month=(int)(months%12)+1;
        int last=(int)(DateSerial(year,month+1,1)-DateSerial(year,month,1));
        /* 31 January plus one month is the last day of February. */
        return DateSerial(year,month,min(t.day,last))+TimeSerial(t.hour,t.minute,t.second);
    }
    double step=k=='W'?7:k=='d' || k=='w'?1:k=='h'?1/24.0:k=='n'?1/1440.0:k=='s'?1/86400.0:0;
    return d+step*count;
}
int DateDiff(String unit,Date from,Date to) {
    Moment a=moment(from),b=moment(to); long long n=0;
    long long s=a.hour*3600+a.minute*60+a.second,e=b.hour*3600+b.minute*60+b.second;
    switch(interval(unit)) {
    case 'y': n=b.year-a.year; break;
    case 'q': n=(b.year-a.year)*4LL+(b.month-1)/3-(a.month-1)/3; break;
    case 'm': n=(b.year-a.year)*12LL+b.month-a.month; break;
    case 'W': n=((b.days-weekday(b.days))-(a.days-weekday(a.days)))/7; break;
    case 'w': n=(b.days-a.days)/7; break;
    case 'd': n=b.days-a.days; break;
    case 'h': n=(b.days-a.days)*24+b.hour-a.hour; break;
    case 'n': n=(b.days-a.days)*1440+e/60-s/60; break;
    case 's': n=(b.days-a.days)*86400+e-s; break;
    }
    return (int)max(INT_MIN,min(n,INT_MAX));
}

/* Format. The pattern decides whether the value is a number or a date. */
typedef struct { wchar_t *s; size_t n,room; } Buffer;
static void put(Buffer *b,wchar_t c) {
    if(b->n==b->room) {
        size_t room=b->room*2+64; wchar_t *s=fresh(room);
        if(b->n) wmemcpy(s,b->s,b->n);
        b->s=s; b->room=room;
    }
    b->s[b->n++]=c;
}
static void puts_to(Buffer *b,String s) { while(*s) put(b,*s++); }
static String finished(Buffer *b) { put(b,0); return b->s; }
/* Steps over quoted or escaped text and copies it when asked. */
static String literal(String p,String end,Buffer *out) {
    if(*p=='\\' && p+1<end) { if(out) put(out,p[1]); return p+2; }
    if(*p!='"') return p;
    for(p++;p<end && *p!='"';p++) if(out) put(out,*p);
    return p<end?p+1:p;
}
static String format_date(Date value,String pattern) {
    Moment t=moment(value); Buffer out={0};
    String end=pattern+wcslen(pattern); int clock12=0,hours=0;
    for(String p=pattern;p<end;) {
        String q=literal(p,end,NULL);
        if(q!=p) { p=q; continue; }
        if(!_wcsnicmp(p,L"am/pm",5)) clock12=1;
        p++;
    }
    for(String p=pattern;p<end;) {
        String q=literal(p,end,&out);
        if(q!=p) { p=q; continue; }
        if(!_wcsnicmp(p,L"am/pm",5)) { puts_to(&out,t.hour<12?(*p=='a'?L"am":L"AM"):(*p=='a'?L"pm":L"PM")); p+=5; continue; }
        int c=towlower(*p),n=1;
        while(p+n<end && (int)towlower(p[n])==c) n++;
        /* After an hour, m means minutes. */
        if(c=='m' && hours) c='n';
        String s=NULL;
        switch(c) {
        case 'y': s=n<3?Text(L"%02d",t.year%100):Text(L"%04d",t.year); break;
        case 'm': s=n<3?Text(n==1?L"%d":L"%02d",t.month):n==3?locale((LCTYPE)(LOCALE_SABBREVMONTHNAME1+t.month-1)):MonthName(t.month); break;
        case 'd': { int w=weekday(t.days);
            s=n<3?Text(n==1?L"%d":L"%02d",t.day):n==3?locale((LCTYPE)(LOCALE_SABBREVDAYNAME1+(w+5)%7)):WeekdayName(w); break; }
        case 'h': s=Text(n==1?L"%d":L"%02d",clock12?(t.hour+11)%12+1:t.hour); break;
        case 'n': s=Text(n==1?L"%d":L"%02d",t.minute); break;
        case 's': s=Text(n==1?L"%d":L"%02d",t.second); break;
        default: for(int i=0;i<n;i++) put(&out,p[i]); p+=n; continue;
        }
        if(c=='h') hours=1; else hours=0;
        puts_to(&out,s); p+=n;
    }
    return finished(&out);
}
static String format_number(double v,String from,String end) {
    int whole=0,places=0,needed=0,dot=0,commas=0,percent=0;
    for(String p=from;p<end;) {
        String q=literal(p,end,NULL);
        if(q!=p) { p=q; continue; }
        if(*p=='.') dot=1;
        else if(*p==',') commas|=whole && !dot;
        else if(*p=='%') percent++;
        else if(*p=='0' || *p=='#') { if(dot) { places++; if(*p=='0') needed=places; } else whole++; }
        p++;
    }
    places=min(places,30);
    while(percent--) v*=100;
    v=vc_round2(fabs(v),places);
    /* Digits without a sign or a point, whole part first. */
    String digits=Text(L"%.*f",places,v);
    int all=(int)wcscspn(digits,L"."),shown=places;
    String fraction=digits+all+(places>0);
    while(shown>needed && fraction[shown-1]=='0') shown--;
    if(all==1 && *digits=='0') all=0;
    int slot=whole,at=0,decimal=0; dot=0;
    Buffer out={0};
    for(String p=from;p<end;) {
        String q=literal(p,end,&out);
        if(q!=p) { p=q; continue; }
        if(*p=='0' || *p=='#') {
            if(dot) { if(decimal<shown) put(&out,fraction[decimal]); decimal++; }
            else {
                /* The first position also takes every digit that has no
                   position of its own. */
                int last=all-slot+1;
                do {
                    int left=max(all-at,slot);
                    if(at<all && all-at>=slot) { put(&out,digits[at++]); left=all-at+1; }
                    else if(*p!='0') break;
                    else { put(&out,'0'); left=slot; }
                    if(commas && left>1 && left%3==1) put(&out,',');
                } while(at<last);
                slot--;
            }
        } else if(*p=='.') {
            if(!dot && !whole) for(int i=0;i<all;i++) put(&out,digits[i]);
            if(!dot && (shown || needed)) put(&out,'.');
            dot=1;
        } else if(*p!=',') put(&out,*p);
        p++;
    }
    return finished(&out);
}
static String currency(double v) {
    wchar_t plain[400],s[500]=L"";
    swprintf(plain,400,L"%.4f",v);
    return GetCurrencyFormatEx(LOCALE_NAME_USER_DEFAULT,0,plain,NULL,s,500)?keep(s,wcslen(s)):CStr(v);
}
static String windows_date(Date v,DWORD dateFlags,DWORD timeFlags,int date,int time) {
    Moment t=moment(v); SYSTEMTIME st={(WORD)t.year,(WORD)t.month,0,(WORD)t.day,(WORD)t.hour,(WORD)t.minute,(WORD)t.second,0};
    wchar_t a[200]=L"",b[100]=L"";
    if(date) GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,dateFlags,&st,NULL,a,200,NULL);
    if(time) GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT,timeFlags,&st,NULL,b,100);
    return Concat(a,*a && *b?L" ":L"",b);
}
String vc_format1(double v) { return CStr(v); }
String vc_format2(double v,String pattern) {
    static const wchar_t *const names[]={L"General Number",L"Currency",L"Fixed",L"Standard",L"Percent",L"Scientific",L"Yes/No",L"True/False",L"On/Off",
        L"General Date",L"Long Date",L"Medium Date",L"Short Date",L"Long Time",L"Medium Time",L"Short Time"};
    if(!length(pattern)) return CStr(v);
    int k=0;
    while(k<16 && _wcsicmp(pattern,names[k])) k++;
    switch(k) {
    case 0: return CStr(v);
    case 1: return currency(v);
    case 2: pattern=L"0.00"; break;
    case 3: pattern=L"#,##0.00"; break;
    case 4: pattern=L"0.00%"; break;
    case 5: return Text(L"%.2E",v);
    case 6: return v!=0?L"Yes":L"No";
    case 7: return v!=0?L"True":L"False";
    case 8: return v!=0?L"On":L"Off";
    case 9: return windows_date(v,DATE_SHORTDATE,0,floor(v)!=0,v!=floor(v));
    case 10: return windows_date(v,DATE_LONGDATE,0,1,0);
    case 11: return format_date(v,L"dd-mmm-yyyy");
    case 12: return windows_date(v,DATE_SHORTDATE,0,1,0);
    case 13: return windows_date(v,0,0,0,1);
    case 14: return format_date(v,L"hh:nn AM/PM");
    case 15: return format_date(v,L"hh:nn");
    }
    String end=pattern+wcslen(pattern),section[4]={pattern}; int count=1,number=0,date=0;
    for(String p=pattern;p<end;) {
        String q=literal(p,end,NULL);
        if(q!=p) { p=q; continue; }
        if(*p=='0' || *p=='#') number=1;
        if(wcschr(L"ymdhnsYMDHNS",*p)) date=1;
        if(*p==';' && count<4) section[count++]=p+1;
        p++;
    }
    if(!number) {
        if(date) return format_date(v,pattern);
        Buffer out={0};
        for(String p=pattern;p<end;) { String q=literal(p,end,&out); if(q==p) put(&out,*p++); else p=q; }
        return finished(&out);
    }
    if(v!=v || v-v!=0) return CStr(v);
    /* Sections are positive;negative;zero. */
    int s=v<0 && count>1?1:v==0 && count>2?2:0;
    String stop=s+1<count?section[s+1]-1:end,text=format_number(v,section[s],stop);
    if(v<0 && !s) for(String p=text;*p;p++) if(*p>='1' && *p<='9') return Concat(L"-",text);
    return text;
}

/* Files. The last result stays available for ErrorText. */
static DWORD problem;
static int outcome(int ok) { problem=ok?0:GetLastError(); return ok!=0; }
String ErrorText(void) {
    wchar_t s[512]=L"";
    if(!problem) return L"";
    DWORD n=FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,NULL,problem,0,s,512,NULL);
    while(n && iswspace(s[n-1])) s[--n]=0;
    return n?keep(s,n):Text(L"Error %lu",problem);
}
String ReadText(String path) {
    HANDLE f=CreateFileW(some(path),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    LARGE_INTEGER size={0}; DWORD got=0;
    if(!outcome(f!=INVALID_HANDLE_VALUE)) return L"";
    if(!GetFileSizeEx(f,&size) || size.QuadPart>256*1024*1024) { SetLastError(ERROR_FILE_TOO_LARGE); outcome(0); CloseHandle(f); return L""; }
    char *bytes=scrap((size_t)size.QuadPart+2);
    int ok=ReadFile(f,bytes,(DWORD)size.QuadPart,&got,NULL);
    outcome(ok); CloseHandle(f);
    if(!ok || !got) return L"";
    if(got>1 && (unsigned char)bytes[0]==0xff && (unsigned char)bytes[1]==0xfe) return keep((String)(void *)(bytes+2),(got-2)/2);
    int skip=got>2 && !memcmp(bytes,"\xef\xbb\xbf",3)?3:0;
    /* Older files may use the Windows code page. */
    UINT page=CP_UTF8; DWORD strict=MB_ERR_INVALID_CHARS;
    int n=MultiByteToWideChar(page,strict,bytes+skip,(int)got-skip,NULL,0);
    if(!n && got>(DWORD)skip) { page=CP_ACP; strict=0; n=MultiByteToWideChar(page,strict,bytes+skip,(int)got-skip,NULL,0); }
    wchar_t *s=fresh((size_t)n);
    if(n) MultiByteToWideChar(page,strict,bytes+skip,(int)got-skip,s,n);
    return s;
}
static int store(String path,String text,DWORD access,DWORD mode) {
    text=some(text);
    int n=(int)wcslen(text),len=n?WideCharToMultiByte(CP_UTF8,0,text,n,NULL,0,NULL,NULL):0;
    char *bytes=scrap((size_t)len+1); DWORD done=0;
    if(len) WideCharToMultiByte(CP_UTF8,0,text,n,bytes,len,NULL,NULL);
    HANDLE f=CreateFileW(some(path),access,FILE_SHARE_READ,NULL,mode,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!outcome(f!=INVALID_HANDLE_VALUE)) return 0;
    int ok=outcome(WriteFile(f,bytes,(DWORD)len,&done,NULL) && done==(DWORD)len);
    CloseHandle(f); return ok;
}
int WriteText(String path,String text) { return store(path,text,GENERIC_WRITE,CREATE_ALWAYS); }
int AppendText(String path,String text) { return store(path,text,FILE_APPEND_DATA,OPEN_ALWAYS); }
static int attributes(String path,int folder) {
    DWORD a=GetFileAttributesW(some(path));
    return a!=INVALID_FILE_ATTRIBUTES && !!(a&FILE_ATTRIBUTE_DIRECTORY)==folder;
}
int FileExists(String path) { return attributes(path,0); }
int FolderExists(String path) { return attributes(path,1); }
double FileLen(String path) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if(!outcome(GetFileAttributesExW(some(path),GetFileExInfoStandard,&d))) return -1;
    return d.nFileSizeHigh*4294967296.0+d.nFileSizeLow;
}
Date FileDateTime(String path) {
    WIN32_FILE_ATTRIBUTE_DATA d; SYSTEMTIME utc,here;
    if(!outcome(GetFileAttributesExW(some(path),GetFileExInfoStandard,&d)) || !FileTimeToSystemTime(&d.ftLastWriteTime,&utc) ||
       !SystemTimeToTzSpecificLocalTime(NULL,&utc,&here)) return 0;
    return from_system(&here);
}
int FileCopy(String from,String to) { return outcome(CopyFileW(some(from),some(to),FALSE)); }
int RenameFile(String from,String to) { return outcome(MoveFileExW(some(from),some(to),MOVEFILE_COPY_ALLOWED)); }
int Kill(String path) { return outcome(DeleteFileW(some(path))); }
int MkDir(String path) { return outcome(CreateDirectoryW(some(path),NULL)); }
int RmDir(String path) { return outcome(RemoveDirectoryW(some(path))); }
static HANDLE listing=INVALID_HANDLE_VALUE;
String DirNext(void) {
    WIN32_FIND_DATAW item;
    while(listing!=INVALID_HANDLE_VALUE) {
        if(!FindNextFileW(listing,&item)) { FindClose(listing); listing=INVALID_HANDLE_VALUE; break; }
        if(!(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) return keep(item.cFileName,wcslen(item.cFileName));
    }
    return L"";
}
String Dir(String pattern) {
    WIN32_FIND_DATAW item;
    if(listing!=INVALID_HANDLE_VALUE) FindClose(listing);
    listing=FindFirstFileW(some(pattern),&item);
    if(listing==INVALID_HANDLE_VALUE) return L"";
    if(!(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) return keep(item.cFileName,wcslen(item.cFileName));
    return DirNext();
}
String CurDir(void) {
    DWORD n=GetCurrentDirectoryW(0,NULL); wchar_t *s=fresh(n);
    GetCurrentDirectoryW(n+1,s); return s;
}
int ChDir(String path) { return outcome(SetCurrentDirectoryW(some(path))); }
String AppPath(void) {
    wchar_t *s=fresh(32767);
    GetModuleFileNameW(NULL,s,32767);
    wchar_t *slash=wcsrchr(s,'\\');
    if(slash) slash[slash==s+2]=0;
    return s;
}

int vc_shell(String command) {
    size_t n=length(command); wchar_t *line=(wchar_t *)keep(some(command),n);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if(!outcome(CreateProcessW(NULL,line,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi))) return 0;
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return (int)pi.dwProcessId;
}
int Launch(String target) {
    if(!length(target)) return 0;
    return outcome((INT_PTR)ShellExecuteW(GetActiveWindow(),L"open",target,NULL,NULL,SW_SHOWNORMAL)>32);
}
String Environ(String name) {
    DWORD n=GetEnvironmentVariableW(some(name),NULL,0);
    if(!n) return L"";
    wchar_t *s=fresh(n); GetEnvironmentVariableW(name,s,n+1); return s;
}
static int open_clipboard(void) {
    /* Another program may hold it for a moment. */
    for(int i=0;i<10;i++) { if(OpenClipboard(GetActiveWindow())) return 1; Sleep(20); }
    return 0;
}
String ClipboardText(void) {
    String result=L"";
    if(!open_clipboard()) return result;
    HANDLE data=GetClipboardData(CF_UNICODETEXT); String s=data?GlobalLock(data):NULL;
    if(s) { result=keep(s,wcsnlen(s,GlobalSize(data)/sizeof *s)); GlobalUnlock(data); }
    CloseClipboard(); return result;
}
int SetClipboardText(String text) {
    size_t n=length(text); int ok=0;
    HGLOBAL data=GlobalAlloc(GMEM_MOVEABLE,(n+1)*sizeof *text); wchar_t *s=data?GlobalLock(data):NULL;
    if(!s) return 0;
    wmemcpy(s,some(text),n); s[n]=0; GlobalUnlock(data);
    if(open_clipboard()) { EmptyClipboard(); ok=SetClipboardData(CF_UNICODETEXT,data)!=NULL; CloseClipboard(); }
    if(!ok) GlobalFree(data);
    return ok;
}
static String setting_key(String app,String section) {
    if(!length(app) || !length(section) || wcspbrk(app,L"\\/") || wcschr(section,'/')) return NULL;
    return Concat(L"Software\\VisualC Programs\\",app,L"\\",section);
}
int SaveSetting(String app,String section,String key,String value) {
    String at=setting_key(app,section);
    return at && length(key) && !RegSetKeyValueW(HKEY_CURRENT_USER,at,key,REG_SZ,some(value),(DWORD)((length(value)+1)*sizeof *value));
}
String vc_setting4(String app,String section,String key,String missing) {
    String at=setting_key(app,section); DWORD size=0;
    missing=some(missing);
    if(!at || RegGetValueW(HKEY_CURRENT_USER,at,key,RRF_RT_REG_SZ,NULL,NULL,&size)) return missing;
    wchar_t *s=fresh(size/sizeof *s);
    return RegGetValueW(HKEY_CURRENT_USER,at,key,RRF_RT_REG_SZ,NULL,s,&size)?missing:s;
}
String vc_setting3(String app,String section,String key) { return vc_setting4(app,section,key,L""); }
int DeleteSetting(String app,String section,String key) {
    String at=setting_key(app,section);
    return at && length(key) && !RegDeleteKeyValueW(HKEY_CURRENT_USER,at,key);
}
/* Returns zero once the application is closing. */
int DoEvents(void) {
    MSG m;
    while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
        if(m.message==WM_QUIT) { PostQuitMessage((int)m.wParam); return 0; }
        HWND root=m.hwnd?GetAncestor(m.hwnd,GA_ROOT):NULL;
        if(root && vc_key_event(root,&m)) continue;
        if(!root || !IsDialogMessageW(root,&m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    return 1;
}
int Pause(double seconds) {
    ULONGLONG end=GetTickCount64()+(ULONGLONG)(seconds>0?min(seconds,86400.0)*1000:0);
    for(;;) {
        if(!DoEvents()) return 0;
        ULONGLONG now=GetTickCount64();
        if(now>=end) return 1;
        MsgWaitForMultipleObjectsEx(0,NULL,(DWORD)min(end-now,1000),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
}
