/* Settings of the IDE. options.def describes them all. */
#define PAGE(name,description)
typedef struct {
#define SWITCH(field,start,label,description) DWORD field;
#define PICK(field,start,choices,label,description) DWORD field;
#define AMOUNT(field,start,lowest,largest,unit,label,description) DWORD field;
#include "options.def"
    DWORD scheme; /* 0 follows the theme, then schemes.def, then own colors. */
    DWORD colors[8]; /* 0xRRGGBB, in the order of schemes.def. */
    wchar_t face[32];
} Options;
#define PAGE(name,description)
static const Options defaults={
#define SWITCH(field,start,label,description) .field=start,
#define PICK(field,start,choices,label,description) .field=start,
#define AMOUNT(field,start,lowest,largest,unit,label,description) .field=start,
#include "options.def"
    .face=L"Consolas",.colors={0xFFFFFF,0x1A2230,0x6A2EAF,0xA2430D,0xA2430D,0x197737,0x00649C,0x6A2EAF}
};
static Options options={
#define SWITCH(field,start,label,description) .field=start,
#define PICK(field,start,choices,label,description) .field=start,
#define AMOUNT(field,start,lowest,largest,unit,label,description) .field=start,
#include "options.def"
    .face=L"Consolas"
};
/* Each inclusion of options.def leaves the macros undefined. */
enum { OPTION_PAGE, OPTION_SWITCH, OPTION_PICK, OPTION_AMOUNT };
typedef struct { int kind; PCWSTR name; size_t at; DWORD low,high; PCWSTR words,label,help; } OptionRow;
static const OptionRow optionRows[]={
#define PAGE(name,description) {OPTION_PAGE,VC_WIDEN(name),0,0,0,NULL,VC_WIDEN(name),VC_WIDEN(description)},
#define SWITCH(field,start,label,description) {OPTION_SWITCH,VC_WIDEN(#field),offsetof(Options,field),0,1,NULL,VC_WIDEN(label),VC_WIDEN(description)},
#define PICK(field,start,choices,label,description) {OPTION_PICK,VC_WIDEN(#field),offsetof(Options,field),0,20,VC_WIDEN(choices),VC_WIDEN(label),VC_WIDEN(description)},
#define AMOUNT(field,start,lowest,largest,unit,label,description) {OPTION_AMOUNT,VC_WIDEN(#field),offsetof(Options,field),lowest,largest,VC_WIDEN(unit),VC_WIDEN(label),VC_WIDEN(description)},
#include "options.def"
};
static const struct Scheme { PCWSTR name; DWORD colors[8]; } schemes[]={
#define SCHEME(name,...) {VC_WIDEN(name),{__VA_ARGS__}},
#include "schemes.def"
};
#define OWN_COLORS ((DWORD)_countof(schemes)+1)
static DWORD *option_at(Options *o,const OptionRow *r) { return (DWORD *)(void *)((char *)o+r->at); }
static void clean_options(Options *o) {
    for(size_t i=0;i<_countof(optionRows);i++) {
        const OptionRow *r=optionRows+i;
        if(r->kind==OPTION_PAGE) continue;
        DWORD high=r->high;
        if(r->kind==OPTION_PICK) { high=0; for(PCWSTR p=r->words;*p;p++) high+=*p=='|'; }
        if(*option_at(o,r)<r->low || *option_at(o,r)>high) *option_at(o,r)=*option_at((Options *)&defaults,r);
    }
    if(o->scheme>OWN_COLORS) o->scheme=0;
    if(!*o->face) wcscpy(o->face,defaults.face);
}
/* Each setting is a value of its own, so versions can add and remove them. */
static void preferences(int save) {
    static const wchar_t key[]=L"Software\\VisualC\\Options";
    DWORD size;
    if(save) {
        for(size_t i=0;i<_countof(optionRows);i++) if(optionRows[i].kind!=OPTION_PAGE)
            RegSetKeyValueW(HKEY_CURRENT_USER,key,optionRows[i].name,REG_DWORD,option_at(&options,optionRows+i),sizeof(DWORD));
        RegSetKeyValueW(HKEY_CURRENT_USER,key,L"scheme",REG_DWORD,&options.scheme,sizeof(DWORD));
        RegSetKeyValueW(HKEY_CURRENT_USER,key,L"colors",REG_BINARY,options.colors,sizeof options.colors);
        RegSetKeyValueW(HKEY_CURRENT_USER,key,L"face",REG_SZ,options.face,(DWORD)((wcslen(options.face)+1)*sizeof(wchar_t)));
        return;
    }
    Options o=defaults;
    /* Versions up to 1.x kept eleven numbers in one block. */
    DWORD old[11]; size=sizeof old;
    if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\VisualC",L"Preferences1",RRF_RT_REG_BINARY,NULL,old,&size)==ERROR_SUCCESS && size==sizeof old) {
        o.theme=old[0]; o.completion=old[1]; o.diagnostics=old[2]; o.syntax=old[3]; o.spaces=old[4]; o.updates=old[5];
        o.autoOutput=old[6]; o.gridSize=old[7]; o.editorSize=old[8]; o.confirmRemove=old[9]; o.remember=old[10];
    }
    for(size_t i=0;i<_countof(optionRows);i++) if(optionRows[i].kind!=OPTION_PAGE) {
        size=sizeof(DWORD); DWORD v;
        if(RegGetValueW(HKEY_CURRENT_USER,key,optionRows[i].name,RRF_RT_REG_DWORD,NULL,&v,&size)==ERROR_SUCCESS) *option_at(&o,optionRows+i)=v;
    }
    DWORD v,colors[8]; wchar_t face[32];
    size=sizeof v; if(RegGetValueW(HKEY_CURRENT_USER,key,L"scheme",RRF_RT_REG_DWORD,NULL,&v,&size)==ERROR_SUCCESS) o.scheme=v;
    size=sizeof colors; if(RegGetValueW(HKEY_CURRENT_USER,key,L"colors",RRF_RT_REG_BINARY,NULL,colors,&size)==ERROR_SUCCESS && size==sizeof colors) memcpy(o.colors,colors,sizeof colors);
    size=sizeof face; if(RegGetValueW(HKEY_CURRENT_USER,key,L"face",RRF_RT_REG_SZ,NULL,face,&size)==ERROR_SUCCESS) wcscpy(o.face,face);
    clean_options(&o); options=o;
}
/* The colors in use. The first scheme pair belongs to the two themes. */
enum { CODE_BACK, CODE_TEXT, CODE_KEYWORD, CODE_STRING, CODE_NUMBER, CODE_COMMENT, CODE_CALL, CODE_DIRECTIVE, CODE_COLORS };
static const PCWSTR colorNames[CODE_COLORS]={L"Background",L"Text",L"Keywords",L"Strings",L"Numbers",L"Comments",L"Functions",L"Directives"};
static COLORREF code[CODE_COLORS];
static void palette_of(const Options *o,int dark,COLORREF paper,COLORREF text,COLORREF *out) {
    const DWORD *from=!o->scheme?schemes[dark].colors:o->scheme==OWN_COLORS?o->colors:schemes[o->scheme-1].colors;
    for(int i=0;i<CODE_COLORS;i++) out[i]=RGB(from[i]>>16&255,from[i]>>8&255,from[i]&255);
    if(!o->scheme) { out[CODE_BACK]=paper; out[CODE_TEXT]=text; }
}
