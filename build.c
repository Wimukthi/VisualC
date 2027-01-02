#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <direct.h>
#include <io.h>
#include "build.h"

/* Declarations shared by every form and by extra source files (ui.h).
   tools/reference.mjs reads this list, so keep one prototype per line. */
static const char api[]=
    "void ui_set_number(UiControl,unsigned);\n"
    "void ui_set_int(UiControl,int);\n"
    "int ui_get_int(UiControl,int *);\n"
    "void ui_text(UiControl,const wchar_t *);\n"
    "int ui_read(UiControl,wchar_t *,int);\n"
    "int ui_checked(UiControl);\n"
    "void ui_check(UiControl,int);\n"
    "void ui_enable(UiControl,int);\n"
    "void ui_visible(UiControl,int);\n"
    "void ui_focus(UiControl);\n"
    "int ui_index(UiControl);\n"
    "int ui_select(UiControl,int);\n"
    "int ui_add(UiControl,const wchar_t *);\n"
    "int ui_remove(UiControl,int);\n"
    "void ui_clear(UiControl);\n"
    "int ui_count(UiControl);\n"
    "int ui_item(UiControl,int,wchar_t *,int);\n"
    "void ui_message(const wchar_t *);\n"
    "int ui_ask(const wchar_t *);\n"
    "int ui_open_file(wchar_t *,int,const wchar_t *);\n"
    "int ui_save_file(wchar_t *,int,const wchar_t *);\n"
    "int ui_show(int);\n"
    "void ui_close(int);\n"
    "int ui_key(void);\n"
    "void ui_cancel(void);\n"
    "int ui_value(UiControl);\n"
    "void ui_position(UiControl,int);\n"
    "int ui_picture(UiControl,const wchar_t *);\n"
    "void ui_draw_clear(UiControl,int);\n"
    "void ui_draw_line(UiControl,double,double,double,double,int,double);\n"
    "void ui_draw_circle(UiControl,double,double,double,int);\n"
    "void ui_draw_box(UiControl,double,double,double,double,int);\n"
    "void ui_draw_text(UiControl,double,double,const wchar_t *,double,int);\n"
    "int ui_width(UiControl);\n"
    "int ui_height(UiControl);\n"
    "int ui_mouse_x(UiControl);\n"
    "int ui_mouse_y(UiControl);\n"
    "int ui_mouse_down(void);\n"
    "int ui_key_down(int);\n"
    "void ui_directory(UiControl,const wchar_t *,int);\n"
    "void ui_color(UiControl,int);\n"
    "void ui_back(UiControl,int);\n"
    "const wchar_t *ui_tag(UiControl);\n"
    "int ui_selected(UiControl,int);\n"
    "void ui_range(UiControl,int,int);\n"
    "int ui_set_cell(UiControl,int,int,const wchar_t *);\n"
    "int ui_cell(UiControl,int,int,wchar_t *,int);\n"
    "int ui_add_child(UiControl,int,const wchar_t *);\n"
    "void ui_expand(UiControl,int,int);\n"
    "double ui_date(UiControl);\n"
    "void ui_set_date(UiControl,double);\n"
    "int ui_rich_load(UiControl,const wchar_t *);\n"
    "int ui_rich_save(UiControl,const wchar_t *);\n"
    "int ui_rich_format(UiControl,const wchar_t *);\n"
    "int ui_db_move(UiControl,int);\n"
    "int ui_db_new(UiControl);\n"
    "int ui_db_save(UiControl);\n"
    "int ui_db_delete(UiControl);\n"
    "const wchar_t *ui_db_error(UiControl);\n"
    "int ui_ax_set(UiControl,const wchar_t *,const wchar_t *);\n"
    "int ui_ax_get(UiControl,const wchar_t *,wchar_t *,int);\n"
    "int ui_ax_call(UiControl,const wchar_t *,const wchar_t *);\n"
    "long ui_ax_event(UiControl);\n"
    "void *ui_ax_dispatch(UiControl);\n";

typedef struct {
    char kind[16],name[64],anchor[124],fn[64],text[1024];
    const char *binding;
    int x,y,w,h,image;
    /* UTF-8 needs up to three bytes for one UTF-16 unit. */
#define PROP_NUMBER(key,field,largest) int field;
#define PROP_TEXT(key,field,room) char field[3*room];
#define PROP_EVENT(key,field) char field[64];
#include "properties.def"
} Row;
typedef struct {
#define FORM_NUMBER(key,field,largest) int field;
#define FORM_TEXT(key,field,room) char field[3*room];
#define FORM_EVENT(key,field) char field[64];
#include "properties.def"
} FormProps;
/* kind is n for a number, e for a handler and t for text. */
typedef struct { const char *key,*field; int kind,limit; size_t at; } Property;
static const Property rowProps[]={
#define PROP_NUMBER(key,field,largest) {#key,#field,'n',largest,offsetof(Row,field)},
#define PROP_TEXT(key,field,room) {#key,#field,'t',3*room,offsetof(Row,field)},
#define PROP_EVENT(key,field) {#key,#field,'e',64,offsetof(Row,field)},
#include "properties.def"
};
static const Property formProps[]={
#define FORM_NUMBER(key,field,largest) {#key,#field,'n',largest,offsetof(FormProps,field)},
#define FORM_TEXT(key,field,room) {#key,#field,'t',3*room,offsetof(FormProps,field)},
#define FORM_EVENT(key,field) {#key,#field,'e',64,offsetof(FormProps,field)},
#include "properties.def"
};
enum { ROW_PROPS=sizeof rowProps/sizeof *rowProps, FORM_PROPS=sizeof formProps/sizeof *formProps };
static char problem[400]; /* Shown in Output when a form cannot be generated. */
static int imageId;

static int identifier(const char *s) {
    return *s && *s >= 'a' && *s <= 'z' &&
        !s[strspn(s,"abcdefghijklmnopqrstuvwxyz_0123456789")];
}
static int complain(const char *what,const char *line) {
    _snprintf(problem,sizeof problem-1,"%s: %.240s",what,line);
    problem[strcspn(problem,"\r\n")]=0;
    return 1;
}
/* These are drawn by widgets.c. */
static int newer_kind(const char *kind) {
    static const char *const kinds[]={"TabControl","ProgressBar","Slider","NumberBox","DatePicker","Calendar","ListView","TreeView","RichTextBox","LinkLabel","StatusBar"};
    for(size_t i=0;i<sizeof kinds/sizeof *kinds;i++) if(!strcmp(kind,kinds[i])) return 1;
    return 0;
}
static int known_kind(const char *kind) {
    static const char *const kinds[]={"Edit","Label","Button","TextBox","CheckBox","Radio","ListBox",
        "ComboBox","Frame","PictureBox","Image","HScrollBar","VScrollBar","Timer","DriveListBox",
        "DirListBox","FileListBox","Shape","Line","Data","OLE","ActiveX"};
    for(size_t i=0;i<sizeof kinds/sizeof *kinds;i++) if(!strcmp(kind,kinds[i])) return 1;
    return newer_kind(kind);
}
static void quote(FILE *out,const char *s) {
    fputs("L\"",out);
    for(;*s && *s!='\r' && *s!='\n';s++) {
        /* An escaped question mark cannot start a trigraph. */
        if(*s=='"' || *s=='\\' || *s=='?') fputc('\\',out);
        fputc(*s,out);
    }
    fputc('"',out);
}
/* Shortcut names map to virtual keys. Zero means the text is not valid. */
static int shortcut_key(const char *s,int *mods) {
    *mods=0;
    for(;;) {
        if(!_strnicmp(s,"Ctrl+",5)) { *mods|=1; s+=5; }
        else if(!_strnicmp(s,"Shift+",6)) { *mods|=2; s+=6; }
        else if(!_strnicmp(s,"Alt+",4)) { *mods|=4; s+=4; }
        else break;
    }
    if(s[0] && !s[1]) {
        int c=s[0]>='a' && s[0]<='z'?s[0]-32:s[0];
        /* A bare letter would swallow ordinary typing. */
        return (*mods&5) && ((c>='A' && c<='Z') || (c>='0' && c<='9'))?c:0;
    }
    if((s[0]=='F' || s[0]=='f') && s[1]>='1' && s[1]<='9') {
        char *end; long n=strtol(s+1,&end,10);
        return !*end && n<=24?0x6f+(int)n:0;
    }
    if(!_stricmp(s,"Del")) return 0x2e;
    if(!_stricmp(s,"Ins")) return 0x2d;
    return 0;
}
/* "&File" starts a menu. Indented lines are its items, for example
   "  &Open… [Ctrl+O] > open_click". A single dash is a separator. */
int menu_line(const char *text,MenuLine *out) {
    *out=(MenuLine){0};
    char s[300];
    size_t n=strcspn(text,"\r\n");
    if(n>=sizeof s) return 0;
    memcpy(s,text,n); s[n]=0;
    char *p=s+strspn(s," \t");
    out->level=p!=s;
    while(n && (s[n-1]==' ' || s[n-1]=='\t')) s[--n]=0;
    if(!*p) return 0;
    if(!strcmp(p,"-")) { out->separator=1; return out->level; }
    char *arrow=strrchr(p,'>');
    if(arrow) {
        char *name=arrow+1; name+=strspn(name," \t");
        if(!out->level || strlen(name)>=sizeof out->handler || !identifier(name)) return 0;
        strcpy(out->handler,name);
        while(arrow>p && (arrow[-1]==' ' || arrow[-1]=='\t')) arrow--;
        *arrow=0;
    }
    n=strlen(p);
    char *open=strrchr(p,'[');
    if(open && n && p[n-1]==']') {
        p[n-1]=0;
        if(!out->level || strlen(open+1)>=sizeof out->shortcut) return 0;
        strcpy(out->shortcut,open+1);
        out->key=shortcut_key(out->shortcut,&out->mods);
        if(!out->key) return 0;
        while(open>p && (open[-1]==' ' || open[-1]=='\t')) open--;
        *open=0;
    }
    if(!*p || strlen(p)>=sizeof out->caption) return 0;
    strcpy(out->caption,p);
    return 1;
}
/* Text values write spaces as %20 and percent signs as %25. */
static int decode_value(char *s) {
    char *out=s;
    for(;*s;s++) {
        if(*s!='%') { *out++=*s; continue; }
        char hex[3]={s[1],s[1]?s[2]:0},*end;
        long c=strtol(hex,&end,16);
        if(strlen(hex)!=2 || *end || c<32) return 0;
        *out++=(char)c; s+=2;
    }
    *out=0; return 1;
}
/* Optional settings follow their control on a line starting with a dot.
   Before the first control they describe the form itself. */
static int properties(char *line,Row *r,FormProps *form) {
    for(char *t=strtok(line+1," \r\n");t;t=strtok(NULL," \r\n")) {
        char *v=strchr(t,'=');
        if(!v) return 0;
        *v++=0;
        const Property *p=r?rowProps:formProps,*end=p+(r?ROW_PROPS:FORM_PROPS);
        while(p<end && strcmp(t,p->key)) p++;
        if(p==end) return 0;
        char *at=(r?(char *)r:(char *)form)+p->at;
        if(p->kind=='n') {
            if(!*v || strlen(v)>8 || v[strspn(v,"0123456789")] || atoi(v)>p->limit) return 0;
            *(int *)at=atoi(v);
        } else {
            if(p->kind=='t'?!decode_value(v):!identifier(v)) return 0;
            if(strlen(v)>=(size_t)p->limit) return 0;
            strcpy(at,v);
        }
    }
    return 1;
}
static void declare(FILE *out,int index,const char *fn) {
    if(!*fn || *fn=='-') return;
    if(index) fprintf(out,"#define %s vc%d_%s\n",fn,index,fn);
    fprintf(out,"void %s(Main *);\n",fn);
}
static void handler(FILE *out,const char *fn) {
    fprintf(out,",%s",*fn && *fn!='-'?fn:"NULL");
}
/* Emit one header containing the public form and a private binding table. */
static int generate(FILE *in, FILE *out,int index,int *extras,int ide,const char *dir) {
    char title[256], line[2048];
    int startX=0,startY=0,db=0,ax=0,widgets=0,pages=0;
    int version, width, height, rc=1;
    Row *rows=NULL; int count=0,capacity=0,skipped=0;
    char (*menu)[300]=NULL; int menus=0,menuCapacity=0;
    FormProps form={0};
    if (!fgets(line,sizeof line,in)) return complain("Empty form file","");
    if (
        sscanf(line,"%255[^|] | %d %d %d %d %d",title,&version,&width,&height,&startX,&startY)<4 && sscanf(line,"%255s %d %d %d",title,&version,&width,&height)!=4) return complain("Invalid form header",line);
    if (strpbrk(title,"\"\\\r\n") || version!=1 || width<100 || height<100) return complain("Invalid form header",line);
    while (fgets(line,sizeof line,in)) {
        if(!line[strspn(line," \t\r\n")] || *line=='%') continue;
        if(*line=='!') {
            MenuLine item;
            if(strlen(line)>=302 || !menu_line(line+1+(line[1]==' '),&item)) { complain("Invalid menu line",line); goto done; }
            if(!menus && item.level) { complain("A menu must start with a heading",line); goto done; }
            if(menus==menuCapacity) {
                menuCapacity=menuCapacity*2+16;
                void *grown=realloc(menu,menuCapacity*sizeof *menu);
                if(!grown) goto done;
                menu=grown;
            }
            strcpy(menu[menus++],line+1+(line[1]==' '));
            continue;
        }
        if(*line=='.') {
            if(skipped) continue;
            char copy[2048]; strcpy(copy,line);
            if(!properties(line,count?rows+count-1:NULL,&form)) { complain("Invalid property line",copy); goto done; }
            continue;
        }
        if(count==capacity) {
            capacity=capacity*2+32;
            Row *grown=realloc(rows,capacity*sizeof *rows);
            if(!grown) goto done;
            rows=grown;
        }
        Row *r=rows+count;
        *r=(Row){0};
        int n=0;
        if (sscanf(line,"%15s %63s %d %d %d %d %123s %63s%n",
            r->kind,r->name,&r->x,&r->y,&r->w,&r->h,r->anchor,r->fn,&n)!=8) { complain("Invalid control",line); goto done; }
        skipped=ide && strcmp(r->name,"source") && strcmp(r->name,"status");
        if (skipped) continue; /* Other controls use the shared surface factory. */
        char *s=line+n;
        if(*s==' ') s++;
        s[strcspn(s,"\r\n")]=0;
        if(strlen(s)>=sizeof r->text) { complain("Text is too long",r->name); goto done; }
        strcpy(r->text,s);
        char *binding=strchr(r->anchor,':');
        if (binding) {
            *binding++=0;
            if (binding[strspn(binding,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.")]) { complain("Invalid binding",line); goto done; }
        }
        if (!strcmp(r->kind,"Data") && !strncmp(r->text,"sqlite:",7)) db=1;
        if (!strcmp(r->kind,"ActiveX")) ax=1;
        if (!identifier(r->name) || (strcmp(r->fn,"-") && !identifier(r->fn)) || !known_kind(r->kind) ||
            r->x<0 || r->y<0 || r->w<1 || r->h<1 || strspn(r->anchor,"-xybr")!=strlen(r->anchor)) { complain("Invalid control",line); goto done; }
        /* The IDE snapshots each picture beside the form. Embed it so the
           executable does not depend on the original file. */
        if(dir && (*r->picture || ((!strcmp(r->kind,"PictureBox") || !strcmp(r->kind,"Image")) && *r->text))) {
            char file[300]; sprintf(file,"%s/img%d.dat",dir,count);
            if(!_access(file,0)) r->image=++imageId;
        }
        count++;
    }
    if (ferror(in)) goto done;
    for(int i=0;i<count;i++) { widgets|=newer_kind(rows[i].kind); pages|=*rows[i].holder!=0; }
    if (index) fprintf(out,"#define VC_FORM %d\n",index);
    fprintf(out,"#pragma once\n#include <stddef.h>\n#include \"state.h\"\n"
        "typedef struct HWND__ *UiControl;\n"
        "typedef struct { MainState state;\n");
    for(int i=0;i<count;i++) fprintf(out,"    UiControl %s;\n",rows[i].name);
    fputs("} Main;\n",out); fputs(api,out);
    declare(out,index,form.load); declare(out,index,form.close);
    declare(out,index,form.resize); declare(out,index,form.key);
    for(int i=0;i<count;i++) {
        declare(out,index,rows[i].fn); declare(out,index,rows[i].focus);
        declare(out,index,rows[i].leave); declare(out,index,rows[i].twice);
        declare(out,index,rows[i].enter); declare(out,index,rows[i].depart); declare(out,index,rows[i].right);
    }
    for(int i=0;i<menus;i++) {
        MenuLine item; menu_line(menu[i],&item);
        declare(out,index,item.handler);
    }
    if (db) fputs("#define VC_DB 1\n",out);
    if (ax) fputs("#define VC_AX 1\n",out);
    if (widgets) fputs("#define VC_WIDGETS 1\n",out);
    if (pages) fputs("#define VC_PAGES 1\n",out);
    fputs("#ifdef VISUALC_RUNTIME\n",out);
    if(form.fixed) fputs("#define VC_FIXED 1\n",out);
    if(form.nomin) fputs("#define VC_NOMIN 1\n",out);
    if(form.nomax) fputs("#define VC_NOMAX 1\n",out);
    if(form.nobar) fputs("#define VC_NOBAR 1\n",out);
    if(form.noclose) fputs("#define VC_NOCLOSE 1\n",out);
    if(form.notask) fputs("#define VC_NOTASK 1\n",out);
    if(form.color) fprintf(out,"#define VC_INK %d\n",form.color);
    if(form.leastWidth) fprintf(out,"#define VC_LEAST_WIDTH %d\n",form.leastWidth);
    if(form.leastHeight) fprintf(out,"#define VC_LEAST_HEIGHT %d\n",form.leastHeight);
    if(form.mostWidth) fprintf(out,"#define VC_MOST_WIDTH %d\n",form.mostWidth);
    if(form.mostHeight) fprintf(out,"#define VC_MOST_HEIGHT %d\n",form.mostHeight);
    for(int i=0;i<count;i++) if(*rows[i].enter || *rows[i].depart || *rows[i].right) { fputs("#define VC_MICE 1\n",out); break; }
    if(dir && *form.icon) {
        char file[300]; sprintf(file,"%s/icon.ico",dir);
        if(!_access(file,0)) fprintf(out,"#define VC_ICON %d\n",index);
    }
    if(form.maximized) fputs("#define VC_MAXIMIZED 1\n",out);
    if(form.topmost) fputs("#define VC_TOPMOST 1\n",out);
    if(form.opacity) fprintf(out,"#define VC_OPACITY %d\n",max(20,form.opacity));
    if(form.back) fprintf(out,"#define VC_BACK %d\n",form.back);
    if(form.font) fprintf(out,"#define VC_FONT_SIZE %d\n",max(6,form.font));
    if(*form.face) { fputs("#define VC_FONT ",out); quote(out,form.face); fputc('\n',out); }
    if(*form.load) fprintf(out,"#define VC_ON_LOAD %s\n",form.load);
    if(*form.close) fprintf(out,"#define VC_ON_CLOSE %s\n",form.close);
    if(*form.resize) fprintf(out,"#define VC_ON_RESIZE %s\n",form.resize);
    if(*form.key) fprintf(out,"#define VC_ON_KEY %s\n",form.key);
    fprintf(out,"#define TITLE L\"%s\"\n#define WIDTH_DIP %d\n#define HEIGHT_DIP %d\n"
        "#define START_X %d\n#define START_Y %d\n#define CONTROL_COUNT %d\n"
        "typedef struct { int kind; size_t offset; int x,y,w,h,flags; "
        "void (*click)(Main *); const wchar_t *text,*name,*binding; "
        "int image;",title,width,height,startX,startY,count);
    for(int i=0;i<ROW_PROPS;i++) {
        const Property *p=rowProps+i;
        fprintf(out,p->kind=='n'?" int %s;":p->kind=='t'?" const wchar_t *%s;":" void (*%s)(Main *);",p->field);
    }
    fputs(" } Item;\nstatic const Item items[]={\n",out);
    for(int i=0;i<count;i++) {
        const Row *r=rows+i;
        fprintf(out,"{%s,offsetof(Main,%s),%d,%d,%d,%d,%d,%s,",r->kind,r->name,r->x,r->y,r->w,r->h,
            (!!strchr(r->anchor,'x'))+2*(!!strchr(r->anchor,'y'))+4*(!!strchr(r->anchor,'b'))+8*(!!strchr(r->anchor,'r')),
            *r->fn=='-'?"NULL":r->fn);
        quote(out,r->text);
        const char *binding=strlen(r->anchor)<sizeof r->anchor-1 && r->anchor[strlen(r->anchor)+1]?r->anchor+strlen(r->anchor)+1:"";
        fprintf(out,",L\"%s\",L\"%s\",%d",r->name,binding,r->image?2000+r->image:0);
        for(int j=0;j<ROW_PROPS;j++) {
            const Property *p=rowProps+j; const char *at=(const char *)r+p->at;
            if(p->kind=='n') { if(*(const int *)at) fprintf(out,",.%s=%d",p->field,*(const int *)at); }
            else if(*at) {
                fprintf(out,",.%s=",p->field);
                if(p->kind=='t') quote(out,at); else fputs(at,out);
            }
        }
        fputs("},\n",out);
    }
    if (!count) fputs("{0},\n",out);
    fputs("};\n",out);
    if(menus) {
        fprintf(out,"#define VC_MENU %d\nstatic const struct { int level,key,mods; const wchar_t *text; void (*click)(Main *); } menuItems[]={\n",menus);
        for(int i=0;i<menus;i++) {
            MenuLine item; menu_line(menu[i],&item);
            fprintf(out,"{%d,%d,%d,",item.level,item.key,item.mods);
            char caption[200];
            sprintf(caption,"%s%s%s",item.caption,*item.shortcut?"\x01":"",item.shortcut);
            if(item.separator) fputs("NULL",out);
            else {
                char *tab=strchr(caption,1);
                if(tab) *tab=0;
                quote(out,caption);
                if(tab) { fputs(" L\"\\t\" ",out); quote(out,tab+1); }
            }
            handler(out,item.handler); fputs("},\n",out);
        }
        fputs("};\n",out);
    }
    fputs("#endif\n",out);
    if (extras) *extras|=db|(ax<<1)|(widgets<<2);
    rc=ferror(out);
done:
    free(rows); free(menu);
    return rc;
}

int semantic_header(const char *dir) {
    char path[256];
    sprintf(path,"%s/Main.form",dir);
    FILE *in=fopen(path,"rb");
    if (!in) return 1;
    sprintf(path,"%s/Main.ui.h",dir);
    FILE *out=fopen(path,"w");
    int rc=!out || generate(in,out,0,NULL,0,NULL);
    fclose(in);
    if(out && fclose(out)) rc=1;
    return rc;
}

/* Compiler processes run without a console window inside one job object,
   so a cancelled build takes its whole process tree down. */
static HANDLE compilers;
static volatile LONG cancelled;
void cancel_build(void) {
    InterlockedExchange(&cancelled,1);
    if(compilers) TerminateJobObject(compilers,1);
}
static void begin_build(void) {
    InterlockedExchange(&cancelled,0);
    if(!compilers) compilers=CreateJobObjectW(NULL,NULL);
}
static HANDLE spawn(const char *cmd,int tracked) {
    char line[700];
    if((tracked && cancelled) || strlen(cmd)>600) return NULL;
    /* Without call, cmd.exe can report success for a script that failed. */
    sprintf(line,"cmd.exe /d /s /c \"call %s\"",cmd);
    STARTUPINFOA si={0}; PROCESS_INFORMATION pi;
    si.cb=sizeof si;
    /* A console caller such as bootstrap.exe keeps its own output. */
    DWORD flags=CREATE_SUSPENDED|(GetConsoleCP()?0:CREATE_NO_WINDOW);
    if(!CreateProcessA(NULL,line,NULL,NULL,FALSE,flags,NULL,NULL,&si,&pi)) return NULL;
    if(tracked && compilers) AssignProcessToJobObject(compilers,pi.hProcess);
    ResumeThread(pi.hThread); CloseHandle(pi.hThread);
    /* Closes the race with a cancel request made before the assignment. */
    if(tracked && cancelled) TerminateProcess(pi.hProcess,1);
    return pi.hProcess;
}
static int finish(HANDLE process) {
    DWORD code=1;
    if(!process) return 1;
    WaitForSingleObject(process,INFINITE);
    GetExitCodeProcess(process,&code); CloseHandle(process);
    return cancelled?1:(int)code;
}
/* The semantic service needs the compiler's include directories once. */
void build_includes(void) {
    HANDLE process=spawn(".\\compile.cmd includePaths only >nul 2>nul",0);
    if(!process) return;
    WaitForSingleObject(process,INFINITE); CloseHandle(process);
}
/* Bootstrap and self-host builds share this entry point. The target selects
   an output directory, never an arbitrary command line. The IDE also runs
   ide/generate.c in the compiler script to build its additional surfaces. */
int build_project(const char *target) {
    int test=!strcmp(target,"test");
    int app=test || !strcmp(target,"counter");
    int host=!strncmp(target,"host",4) && target[4] && strlen(target)<17 && !target[4+strspn(target+4,"0123456789")];
    if (!app && !host && strcmp(target,"seed") && strcmp(target,"next") && strcmp(target,"verify")) return 1;
    char path[128], cmd[256];
    sprintf(path,"build/%s",target);
    _mkdir(path);
    strcat(path,"/Main.ui.h");
    FILE *in=fopen(app?"Counter/Main.form":"ide/Main.form","rb");
    if (!in) return 2;
    FILE *out=fopen(path,"w");
    int bad=!out || generate(in,out,0,NULL,!app,NULL);
    fclose(in);
    if (out && fclose(out)) bad=1;
    if (bad) { fprintf(stderr,"%s\n",problem); return 3; }
    sprintf(cmd,".\\compile.cmd %s %s %s %s %s",target,app?"Counter":"ide",
        app?"Counter":"VisualC",app?"":"/DIDE build.c",test?"/DTEST_COUNTER":"");
    if(host) sprintf(cmd+strlen(cmd)," >build\\%s\\build.log 2>&1",target);
    begin_build();
    return finish(spawn(cmd,1));
}

/* A unit is recompiled only when something it reads has changed. The key
   covers compiler options, the shared runtime, the form and its source. */
typedef struct {
    char src[120],stem[48];
    unsigned long long key;
    int cacheable,rc; HANDLE process;
} Unit;
static unsigned long long hash(unsigned long long h,const void *data,size_t n) {
    for(const unsigned char *p=data;n--;p++) h=(h^*p)*1099511628211ull;
    return h;
}
static char *slurp(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");
    if(!f) return NULL;
    fseek(f,0,SEEK_END); long n=ftell(f); rewind(f);
    char *data=n>=0?malloc((size_t)n+1):NULL;
    if(data) { *size=fread(data,1,(size_t)n,f); data[*size]=0; }
    fclose(f); return data;
}
static unsigned long long hash_file(unsigned long long h,const char *path) {
    size_t n=0; char *data=slurp(path,&n);
    h=hash(h,path,strlen(path)+1);
    if(data) { h=hash(h,data,n); free(data); }
    return h;
}
/* Project headers are not tracked individually. A unit that includes one
   is always rebuilt, which is cheap next to a stale object file. */
static int self_contained(const char *path) {
    size_t n=0; char *data=slurp(path,&n);
    if(!data) return 0;
    int ok=1;
    for(char *p=data;ok && (p=strstr(p,"include"));p+=7) {
        char *q=p; while(q>data && (q[-1]==' ' || q[-1]=='\t')) q--;
        if(q==data || q[-1]!='#') continue;
        q=p+7; q+=strspn(q," \t");
        if(*q=='<') continue;
        if(strncmp(q,"\"Main.ui.h\"",11) && strncmp(q,"\"state.h\"",9) && strncmp(q,"\"ui.h\"",6) && strncmp(q,"\"vc.h\"",6) &&
           strncmp(q,"\"Main.h\"",8) && strncmp(q,"\"winservice.h\"",14)) ok=0;
    }
    free(data); return ok;
}
static void append_log(FILE *out,const char *path) {
    size_t n=0; char *data=slurp(path,&n);
    if(data) { fwrite(data,1,n,out); free(data); }
}
/* vc.c joins the program only when a source asks for its header. That
   leaves its function names free for everyone else. */
static int mentions(const char *path,const char *word) {
    size_t n=0; char *data=slurp(path,&n);
    int found=data && strstr(data,word);
    free(data); return found;
}
void (*build_progress)(const char *);
static void progress(const char *format,const char *name,int n) {
    char text[200]; if(!build_progress) return;
    snprintf(text,sizeof text,format,name,n); build_progress(text);
}
/* Generated units go by the file they come from. */
static void progress_unit(const Unit *u) {
    const char *leaf=strrchr(u->src,'/'); char name[80];
    if(!strncmp(u->stem,"runtime",7)) { snprintf(name,sizeof name,"Form%s.form",u->stem+7); leaf=name; } else leaf=leaf?leaf+1:u->src;
    progress("Compiling %s",leaf,0);
}
static int compile_units(unsigned id,Unit *units,int count) {
    SYSTEM_INFO info; GetSystemInfo(&info);
    int limit=(int)info.dwNumberOfProcessors,failed=0,next=0,active=0,kept=0;
    HANDLE running[16]; int owner[16];
    limit=limit<1?1:limit>16?16:limit;
    char path[200],cmd[420];
    while(next<count || active) {
        while(next<count && active<limit && !failed && !cancelled) {
            Unit *u=units+next++;
            sprintf(path,"build/work%u/obj/%s.key",id,u->stem);
            size_t n=0; char *stored=slurp(path,&n),key[32];
            sprintf(key,"%016llx",u->key);
            int current=u->cacheable && stored && !strcmp(stored,key);
            free(stored);
            sprintf(path,"build/work%u/obj/%s.o",id,u->stem);
            if(current && !_access(path,0)) { kept++; continue; }
            sprintf(path,"build/work%u/obj/%s.key",id,u->stem); remove(path);
            sprintf(cmd,".\\compiler.cmd work%u unit %s %s >build\\work%u\\obj\\%s.log 2>&1",id,u->src,u->stem,id,u->stem);
            HANDLE process=spawn(cmd,1);
            if(!process) { failed=1; break; }
            progress_unit(u); running[active]=process; owner[active++]=next-1;
        }
        if(!active) break;
        DWORD hit=WaitForMultipleObjects((DWORD)active,running,FALSE,INFINITE);
        int slot=hit<WAIT_OBJECT_0+(DWORD)active?(int)(hit-WAIT_OBJECT_0):0;
        Unit *u=units+owner[slot];
        u->rc=finish(running[slot]);
        running[slot]=running[--active]; owner[slot]=owner[active];
        if(u->rc) { failed=1; continue; }
        sprintf(path,"build/work%u/obj/%s.key",id,u->stem);
        FILE *f=fopen(path,"wb");
        if(f) { fprintf(f,"%016llx",u->key); fclose(f); }
    }
    if(kept && !failed && !cancelled) progress("%s%d unchanged parts are still good","",kept);
    return failed || cancelled;
}
static int report(unsigned id,const char *text) {
    char path[100]; sprintf(path,"build/work%u/output.txt",id);
    FILE *f=fopen(path,"wb");
    if(f) { fputs(text,f); fclose(f); }
    return 3;
}
#define wants_functions(path) mentions(path,"\"vc.h\"")
/* The words the two compiler scripts know the kinds by. */
static const char *const kindNames[KINDS]={"window","console","dll","service","library"};
int build_workspace(unsigned id,int count,int startup,int debug,const Settings *config) {
    int extras=0,rc=3,unitCount=0,functions=0,kind=config->kind,unicode=0;
    char path[256], cmd[420];
    if (count<1 || count>INT_MAX/3 || startup<1 || startup>count || kind<0 || kind>=KINDS) return 1;
    begin_build(); *problem=0; imageId=0;
    /* Extra project sources are listed one per line by the IDE. */
    sprintf(path,"build/work%u/extra.lst",id);
    size_t listSize=0;
    char *list=slurp(path,&listSize);
    int extraCount=0;
    for(char *p=list;p && *p;p++) if(*p=='\n') extraCount++;
    Unit *units=calloc((size_t)count*2+extraCount+8,sizeof *units);
    if(!units) { free(list); return 1; }
    sprintf(path,"build/work%u/obj",id); _mkdir(path);
    sprintf(path,"build/work%u/units.rsp",id);
    FILE *rsp=fopen(path,"wb"),*res=NULL;
    if (!rsp) goto done;
    int llvm=!_access("build/compiler.path",0) || !_access("build/compiler/bin/clang.exe",0);
    /* A watched program stops at the first wrong use of memory. */
    int watched=llvm && debug==2; debug=debug==1;
    int symbols=debug || watched || config->symbols;
    if(kind) fprintf(rsp,"-Ibuild/work%u/F1\n",id);
    if(llvm) {
        fprintf(rsp,"-DVC_START=%d -DVC_THEME=%d\n",startup,config->theme);
        fputs(config->warn?"-Wall -Wno-trigraphs\n":"-Wall -Wextra -Wno-trigraphs -Wno-unused-parameter -Wno-missing-field-initializers\n",rsp);
        if(config->strict) fputs("-Werror\n",rsp);
        if(debug) fputs("-O0 -DVC_DEBUG\n",rsp);
        else if(watched) fputs("-O0 -fsanitize=address -fno-omit-frame-pointer\n",rsp);
        else fputs(config->optimize==1?"-Os\n":config->optimize==2?"-O0\n":"-O2\n",rsp);
        if(symbols) fputs("-g -gcodeview\n",rsp);
    } else {
        fprintf(rsp,"/DVC_START=%d /DVC_THEME=%d /W%d\n",startup,config->theme,config->warn?3:4);
        if(debug) fputs("/Z7 /Od /DVC_DEBUG\n",rsp);
        else fprintf(rsp,"%s /Gy /Gw\n",config->optimize==1?"/O1":config->optimize==2?"/Od":"/O2");
        if(!debug && config->symbols) fputs("/Z7\n",rsp);
        if(config->strict) fputs("/WX\n",rsp);
    }
    sprintf(path,"build/work%u/ui.h",id);
    FILE *shared=fopen(path,"wb");
    if(!shared) goto done;
    fprintf(shared,"#pragma once\n#include <stddef.h>\ntypedef struct HWND__ *UiControl;\n%s",api);
    if(fclose(shared)) goto done;
    sprintf(path,"build/work%u/app.rc",id);
    res=fopen(path,"wb");
    if(!res) goto done;
    if(kind) {
        sprintf(path,"build/work%u/F1/Main.h",id); functions|=wants_functions(path);
        Unit *u=units+unitCount++;
        u->cacheable=self_contained(path);
        sprintf(u->src,"build/work%u/F1/Main.c",id); strcpy(u->stem,"Main");
        u->cacheable&=self_contained(u->src); functions|=wants_functions(u->src); unicode|=mentions(u->src,"wmain");
    } else for (int n=1;n<=count;n++) {
        char dir[100]; sprintf(dir,"build/work%u/F%d",id,n);
        sprintf(path,"%s/Main.form",dir);
        FILE *in=fopen(path,"rb");
        sprintf(path,"%s/Main.ui.h",dir);
        FILE *out=fopen(path,"w");
        int firstImage=imageId;
        int failed=!in || !out || generate(in,out,n,&extras,0,dir);
        if (in) fclose(in);
        if (out && fclose(out)) failed=1;
        if (failed) {
            char text[500]; sprintf(text,"Form%d: %s\r\n",n,*problem?problem:"cannot read or write the generated files");
            rc=report(id,text); goto done;
        }
        /* Images are numbered in control order, as they were generated. */
        for(int i=0,k=firstImage;k<imageId;i++) {
            sprintf(path,"%s/img%d.dat",dir,i);
            if(!_access(path,0)) fprintf(res,"%d RCDATA \"%s\"\n",2000+ ++k,path);
        }
        /* Windows shows the icon with the lowest number for the file, so the
           first form takes number 1. */
        sprintf(path,"%s/icon.ico",dir);
        if(!_access(path,0)) fprintf(res,"%d ICON \"%s\"\n",n==startup?1:10+n,path);
        Unit *u=units+unitCount++;
        sprintf(u->src,"build/work%u/runtime%d.c",id,n); sprintf(u->stem,"runtime%d",n);
        FILE *unit=fopen(u->src,"w");
        if (!unit) goto done;
        fprintf(unit,"#define VC_HEADER \"F%d/Main.ui.h\"\n#define VC_OPEN vc_open%d\n#define VC_CLASS L\"VisualCForm%d\"\n#include \"../../runtime.c\"\n",n,n,n);
        if(fclose(unit)) goto done;
        sprintf(path,"%s/state.h",dir);
        u->cacheable=self_contained(path); functions|=wants_functions(path);
        u=units+unitCount++;
        sprintf(u->src,"%s/Form%d.c",dir,n); sprintf(u->stem,"Form%d",n);
        u->cacheable=u[-1].cacheable && self_contained(u->src); functions|=wants_functions(u->src);
    }
    FILE *f;
    if(!kind) {
    Unit *dispatch=units+unitCount++;
    sprintf(dispatch->src,"build/work%u/forms.c",id); strcpy(dispatch->stem,"forms"); dispatch->cacheable=1;
    f=fopen(dispatch->src,"w");
    if (!f) goto done;
    for (int n=1;n<=count;n++) fprintf(f,"int vc_open%d(int);\n",n);
    fputs("static int dispatch(int n,int show) { switch(n) {\n",f);
    for (int n=1;n<=count;n++) fprintf(f,"case %d:return vc_open%d(show);\n",n,n);
    fputs("default:return 0;} }\nint ui_show(int n){return dispatch(n,1);}\nvoid ui_close(int n){dispatch(n,0);}\n",f);
    if(fclose(f)) goto done;
    }
    if (extras&1) { strcpy(units[unitCount].src,"binding.c"); units[unitCount].cacheable=1; strcpy(units[unitCount++].stem,"binding"); }
    if (extras&2) { strcpy(units[unitCount].src,"activex.c"); units[unitCount].cacheable=1; strcpy(units[unitCount++].stem,"activex"); }
    if (extras&4) { strcpy(units[unitCount].src,"widgets.c"); units[unitCount].cacheable=1; strcpy(units[unitCount++].stem,"widgets"); }
    for(char *p=list?strtok(list,"\r\n"):NULL;p;p=strtok(NULL,"\r\n")) {
        size_t n=strlen(p);
        if(n<=60) { sprintf(path,"build/work%u/extra/%s",id,p); functions|=wants_functions(path); unicode|=kind && mentions(path,"wmain"); }
        if(n>60 || n<3 || _stricmp(p+n-2,".c")) continue; /* Headers are only included. */
        Unit *u=units+unitCount;
        sprintf(u->src,"build/work%u/extra/%s",id,p); sprintf(u->stem,"extra%d",unitCount);
        u->cacheable=self_contained(u->src); unitCount++;
    }
    if(functions) { strcpy(units[unitCount].src,"vc.c"); units[unitCount].cacheable=1; strcpy(units[unitCount++].stem,"functions"); }
    if(kind==KIND_SERVICE) {
        sprintf(path,"build/work%u/service_name.h",id);
        f=fopen(path,"wb");
        if(!f) goto done;
        fprintf(f,"#define VC_SERVICE L\"%ls\"\n",config->name);
        if(fclose(f)) goto done;
        strcpy(units[unitCount].src,"winservice.c"); units[unitCount].cacheable=1; strcpy(units[unitCount++].stem,"winservice");
    }
    if(kind && (functions || kind==KIND_SERVICE)) { strcpy(units[unitCount].src,"headless.c"); units[unitCount].cacheable=1; strcpy(units[unitCount++].stem,"headless"); }
    fprintf(res,"1 VERSIONINFO\nFILEVERSION %d,%d,%d,0\nPRODUCTVERSION %d,%d,%d,0\nFILETYPE %d\nBEGIN\n"
        " BLOCK \"StringFileInfo\"\n BEGIN\n BLOCK \"040904B0\"\n BEGIN\n"
        " VALUE \"ProductName\", \"%ls\"\n VALUE \"FileDescription\", \"%ls\"\n"
        " VALUE \"FileVersion\", \"%d.%d.%d\"\n END\n END\n"
        " BLOCK \"VarFileInfo\"\n BEGIN\n VALUE \"Translation\", 0x409,1200\n END\nEND\n",
        config->major,config->minor,config->patch,config->major,config->minor,config->patch,kind==KIND_DLL?2:1,
        config->name,config->name,config->major,config->minor,config->patch);
    if(fclose(res)) { res=NULL; goto done; }
    res=NULL;
    /* An import library names its DLL, so the DLL is built under its own name. */
    char name[60]="App";
    if(kind==KIND_DLL) sprintf(name,"%ls",config->name);
    if(!llvm) {
        for(int i=0;i<unitCount;i++) fprintf(rsp,"%s\n",units[i].src);
        if(fclose(rsp)) { rsp=NULL; goto done; }
        rsp=NULL;
        progress("Compiling and linking %s%d source files","",unitCount);
        sprintf(cmd,".\\compile.cmd work%u workspace %s %s %s >build\\work%u\\output.txt 2>&1",id,name,kindNames[kind],symbols?"/DEBUG:FULL /INCREMENTAL:NO":"",id);
        rc=finish(spawn(cmd,1));
        goto done;
    }
    if(fclose(rsp)) { rsp=NULL; goto done; }
    rsp=NULL;
    sprintf(path,"build/work%u/units.rsp",id);
    unsigned long long base=hash_file(hash_file(hash_file(14695981039346656037ull,path),"compiler.cmd"),"build/compiler.path");
    sprintf(path,"build/work%u/ui.h",id); base=hash_file(hash_file(hash_file(hash_file(base,path),"vc.h"),"widgets.h"),"smooth.inc");
    if(kind) {
        sprintf(path,"build/work%u/F1/Main.h",id); base=hash_file(hash_file(hash_file(hash_file(base,path),"winservice.h"),"smooth.inc"),"box.inc");
        sprintf(path,"build/work%u/service_name.h",id); base=hash_file(base,path);
    }
    unsigned long long runtime=hash_file(hash_file(hash_file(hash_file(hash_file(hash_file(base,"draw.inc"),"smooth.inc"),"runtime.c"),"controls.inc"),"theme.inc"),"box.inc");
    for(int i=0;i<unitCount;i++) {
        Unit *u=units+i;
        int form=!kind && i<2*count?i/2+1:0;
        u->key=hash_file(form && !(i&1)?runtime:base,u->src);
        if(form) {
            sprintf(path,"build/work%u/F%d/Main.ui.h",id,form); u->key=hash_file(u->key,path);
            sprintf(path,"build/work%u/F%d/state.h",id,form); u->key=hash_file(u->key,path);
        }
    }
    sprintf(path,"build/work%u/link.rsp",id);
    f=fopen(path,"wb");
    if(!f) goto done;
    for(int i=0;i<unitCount;i++) fprintf(f,"build/work%u/obj/%s.o\n",id,units[i].stem);
    if(extras&1) fprintf(f,"build/work%u/sqlite.a\n",id);
    if(watched) fputs("-fsanitize=address\n",f);
    if(symbols && kind!=KIND_LIBRARY) fprintf(f,"-g -gcodeview -Wl,--pdb=build/work%u/App.pdb\n",id);
    if(fclose(f)) goto done;
    rc=compile_units(id,units,unitCount);
    if(!rc) {
        progress(kind==KIND_LIBRARY?"Collecting the parts of %s.lib":kind==KIND_DLL?"Linking %s.dll":"Linking %s.exe",name,0);
        sprintf(cmd,".\\compiler.cmd work%u link %s %s %s >build\\work%u\\link.log 2>&1",id,name,extras&1?"sqlite":"none",kind==KIND_CONSOLE && unicode?"wconsole":kindNames[kind],id);
        rc=finish(spawn(cmd,1));
        sprintf(path,"build/work%u/link.log",id);
    } else *path=0;
    /* Cached units keep their log, so allowed warnings stay visible. */
    char all[100]; sprintf(all,"build/work%u/output.txt",id);
    f=fopen(all,"wb");
    if(f) {
        char log[120];
        for(int i=0;i<unitCount;i++) { sprintf(log,"build/work%u/obj/%s.log",id,units[i].stem); append_log(f,log); }
        if(*path) append_log(f,path);
        fclose(f);
    }
done:
    if(rsp) fclose(rsp);
    if(res) fclose(res);
    free(units); free(list);
    return rc;
}
