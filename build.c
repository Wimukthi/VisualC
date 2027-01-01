#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <direct.h>
#include <io.h>
#include "build.h"

static int identifier(const char *s) {
    return *s && *s >= 'a' && *s <= 'z' &&
        !s[strspn(s,"abcdefghijklmnopqrstuvwxyz_0123456789")];
}

/* Emit one header containing the public form and a private binding table. */
static int generate(FILE *in, FILE *out,int index,int *extras,int ide) {
    char title[256], line[2048];
    int startX=0,startY=0,db=0,ax=0;
    int version, width, height, count = 0;
    if (!fgets(line,sizeof line,in)) return 1;
    if (
        sscanf(line,"%255[^|] | %d %d %d %d %d",title,&version,&width,&height,&startX,&startY)<4 && sscanf(line,"%255s %d %d %d",title,&version,&width,&height)!=4) return 1;
    if (strpbrk(title,"\"\\\r\n") || version!=1 || width<100 || height<100) return 1;
    if (index) fprintf(out,"#define VC_FORM %d\n",index);
    fprintf(out,"#pragma once\n#include <stddef.h>\n#include \"state.h\"\n"
        "typedef struct HWND__ *UiControl;\n"
        "typedef struct { MainState state;\n");
    /* Read the same rows three times to emit handles, handler declarations
       and the runtime item table in a consistent order. This avoids building
       a second in-memory document model in the application compiler. */
    long start = ftell(in);
    for (int pass=0; pass<3; ++pass) {
        if (fseek(in,start,SEEK_SET)) return 1;
        while (fgets(line,sizeof line,in)) {
            char kind[16],name[64],anchor[124],fn[64];
            int x,y,w,h,n=0;
            if (sscanf(line,"%15s %63s %d %d %d %d %123s %63s%n",
                kind,name,&x,&y,&w,&h,anchor,fn,&n)!=8) return 1;
            if (ide && strcmp(name,"source") && strcmp(name,"status")) continue; /* Other controls use the shared surface factory. */
            char *binding=strchr(anchor,':');
            if (binding) {
                *binding++=0;
                if (binding[strspn(binding,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.")]) return 1;
            } else binding="";
            if (!strcmp(kind,"Data") && !strncmp(line+n," sqlite:",8)) db=1;
            if (!strcmp(kind,"ActiveX")) ax=1;
            if (
                !identifier(name) || (strcmp(fn,"-") && !identifier(fn)) ||
                (strcmp(kind,"Edit") && strcmp(kind,"Label") && strcmp(kind,"Button") &&
                 strcmp(kind,"TextBox") && strcmp(kind,"CheckBox") && strcmp(kind,"Radio") &&
                 strcmp(kind,"ListBox") && strcmp(kind,"ComboBox") &&
                 strcmp(kind,"Frame") &&
                 strcmp(kind,"PictureBox") &&
                 strcmp(kind,"Image") &&
                 strcmp(kind,"HScrollBar") &&
                 strcmp(kind,"VScrollBar") &&
                 strcmp(kind,"Timer") &&
                 strcmp(kind,"DriveListBox") &&
                 strcmp(kind,"DirListBox") &&
                 strcmp(kind,"FileListBox") &&
                 strcmp(kind,"Shape") &&
                 strcmp(kind,"Line") &&
                 strcmp(kind,"Data") &&
                 strcmp(kind,"OLE") && strcmp(kind,"ActiveX")) ||
                x<0 || y<0 || w<1 || h<1 || strspn(anchor,"-xyb")!=strlen(anchor)) return 1;
            if (!pass) {
                count++;
                fprintf(out,"    UiControl %s;\n",name);
            } else if (pass==1) {
                if (*fn!='-') {
                    if (index) fprintf(out,"#define %s vc%d_%s\n",fn,index,fn);
                    fprintf(out,"void %s(Main *);\n",fn);
                }
            } else {
                fprintf(out,"{%s,offsetof(Main,%s),%d,%d,%d,%d,%d,%s,L\"",
                    kind,name,x,y,w,h,(!!strchr(anchor,'x'))+2*(!!strchr(anchor,'y'))+
                    4*(!!strchr(anchor,'b')),*fn=='-'?"NULL":fn);
                char *s=line+n;
                if (*s==' ') ++s;
                for (; *s && *s!='\r' && *s!='\n'; ++s) {
                    if (*s=='"' || *s=='\\') fputc('\\',out);
                    fputc(*s,out);
                }
                fprintf(out,"\" ,L\"%s\",L\"%s\"},\n",name,binding);
            }
        }
        if (ferror(in)) return 1;
        if (!pass) fputs("} Main;\nvoid ui_set_number(UiControl,unsigned);\nvoid ui_text(UiControl,const wchar_t *);\nint ui_read(UiControl,wchar_t *,int);\nint ui_checked(UiControl);\nint ui_index(UiControl);\nvoid ui_message(const wchar_t *);\nint ui_show(int);\nvoid ui_close(int);\nint ui_value(UiControl);\nvoid ui_position(UiControl,int);\nint ui_picture(UiControl,const wchar_t *);\nvoid ui_directory(UiControl,const wchar_t *,int);\nint ui_db_move(UiControl,int);\nint ui_db_new(UiControl);\nint ui_db_save(UiControl);\nint ui_db_delete(UiControl);\nconst wchar_t *ui_db_error(UiControl);\nint ui_ax_set(UiControl,const wchar_t *,const wchar_t *);\nint ui_ax_get(UiControl,const wchar_t *,wchar_t *,int);\nint ui_ax_call(UiControl,const wchar_t *,const wchar_t *);\nlong ui_ax_event(UiControl);\nvoid *ui_ax_dispatch(UiControl);\n",out);
        if (pass==2 && !count) fputs("{0},\n",out);
        if (pass==1 && db) fputs("#define VC_DB 1\n",out);
        if (pass==1 && ax) fputs("#define VC_AX 1\n",out);
        if (pass==1) fprintf(out,"#ifdef VISUALC_RUNTIME\n"
            "#define TITLE L\"%s\"\n#define WIDTH_DIP %d\n#define HEIGHT_DIP %d\n"
            "#define START_X %d\n#define START_Y %d\n#define CONTROL_COUNT %d\n"
            "typedef struct { int kind; size_t offset; int x,y,w,h,flags; "
            "void (*click)(Main *); const wchar_t *text,*name,*binding; } Item;\n"
            "static const Item items[]={\n",title,width,height,startX,startY,count);
    }
    if (extras) *extras|=db|(ax<<1);
    fputs("};\n#endif\n",out);
    return ferror(out);
}

int semantic_header(const char *dir) {
    char path[256];
    sprintf(path,"%s/Main.form",dir);
    FILE *in=fopen(path,"rb");
    if (!in) return 1;
    sprintf(path,"%s/Main.ui.h",dir);
    FILE *out=fopen(path,"w");
    int rc=!out || generate(in,out,0,NULL,0);
    fclose(in);
    if(out && fclose(out)) rc=1;
    return rc;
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
    int bad=!out || generate(in,out,0,NULL,!app);
    fclose(in);
    if (out && fclose(out)) bad=1;
    if (bad) return 3;
    sprintf(cmd,"compile.cmd %s %s %s %s %s",target,app?"Counter":"ide",
        app?"Counter":"VisualC",app?"":"/DIDE build.c",test?"/DTEST_COUNTER":"");
    if(host) sprintf(cmd+strlen(cmd)," >build\\%s\\build.log 2>&1",target);
    return system(cmd);
}

int build_workspace(unsigned id,int count,int startup,int debug,const Settings *config) {
    int extras=0;
    char path[256], cmd[320];
    if (count<1 || count>INT_MAX/3 || startup<1 || startup>count) return 1;
    sprintf(path,"build/work%u/units.rsp",id);
    FILE *rsp=fopen(path,"w");
    if (!rsp) return 1;
    int llvm=!_access("build/compiler.path",0) || !_access("build/compiler/bin/clang.exe",0);
    if(llvm) {
        fprintf(rsp,"-DVC_START=%d -DVC_COUNT=%d -DVC_THEME=%d\n",startup,count,config->theme);
        fputs(config->warn?"-Wall\n":"-Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers\n",rsp);
        if(config->strict) fputs("-Werror\n",rsp);
        if(debug) fputs("-O0 -DVC_DEBUG\n",rsp);
        else fputs(config->optimize==1?"-Os\n":config->optimize==2?"-O0\n":"-O2\n",rsp);
        if(debug || config->symbols) fprintf(rsp,"-g -gcodeview -Wl,--pdb=build/work%u/App.pdb\n",id);
    } else {
        fprintf(rsp,"/DVC_START=%d /DVC_COUNT=%d /DVC_THEME=%d /W%d\n",startup,count,config->theme,config->warn?3:4);
        if(debug) fputs("/Z7 /Od /DVC_DEBUG\n",rsp);
        else fprintf(rsp,"%s /Gy /Gw\n",config->optimize==1?"/O1":config->optimize==2?"/Od":"/O2");
        if(!debug && config->symbols) fputs("/Z7\n",rsp);
        if(config->strict) fputs("/WX\n",rsp);
    }
    for (int n=1;n<=count;n++) {
        sprintf(path,"build/work%u/F%d/Main.form",id,n);
        FILE *in=fopen(path,"rb");
        sprintf(path,"build/work%u/F%d/Main.ui.h",id,n);
        FILE *out=fopen(path,"w");
        int failed=!in || !out || generate(in,out,n,&extras,0);
        if (in) fclose(in);
        if (out && fclose(out)) failed=1;
        if (failed) { fclose(rsp); return 3; }
        sprintf(path,"build/work%u/runtime%d.c",id,n);
        FILE *unit=fopen(path,"w");
        if (!unit) { fclose(rsp); return 3; }
        fprintf(unit,"#define VC_HEADER \"F%d/Main.ui.h\"\n#define VC_OPEN vc_open%d\n#define VC_CLASS L\"VisualCForm%d\"\n#include \"../../runtime.c\"\n",n,n,n);
        fclose(unit);
        fprintf(rsp,"%s build/work%u/F%d/Form%d.c\n",path,id,n,n);
    }
    sprintf(path,"build/work%u/forms.c",id);
    FILE *f=fopen(path,"w");
    if (!f) { fclose(rsp); return 3; }
    for (int n=1;n<=count;n++) fprintf(f,"int vc_open%d(int);\n",n);
    fputs("static int dispatch(int n,int show) { switch(n) {\n",f);
    for (int n=1;n<=count;n++) fprintf(f,"case %d:return vc_open%d(show);\n",n,n);
    fputs("default:return 0;} }\nint ui_show(int n){return dispatch(n,1);}\nvoid ui_close(int n){dispatch(n,0);}\n",f);
    fclose(f);
    if (extras&1) fputs("binding.c\n",rsp);
    if (extras&2) fputs("activex.c\n",rsp);
    fprintf(rsp,"%s\n",path);
    fclose(rsp);
    sprintf(path,"build/work%u/app.rc",id);
    FILE *res=fopen(path,"w");
    if(!res) return 3;
    fprintf(res,"1 VERSIONINFO\nFILEVERSION %d,%d,%d,0\nPRODUCTVERSION %d,%d,%d,0\nFILETYPE 1\nBEGIN\n"
        " BLOCK \"StringFileInfo\"\n BEGIN\n BLOCK \"040904B0\"\n BEGIN\n"
        " VALUE \"ProductName\", \"%ls\"\n VALUE \"FileDescription\", \"%ls\"\n"
        " VALUE \"FileVersion\", \"%d.%d.%d\"\n END\n END\n"
        " BLOCK \"VarFileInfo\"\n BEGIN\n VALUE \"Translation\", 0x409,1200\n END\nEND\n",
        config->major,config->minor,config->patch,config->major,config->minor,config->patch,
        config->name,config->name,config->major,config->minor,config->patch);
    if(fclose(res)) return 3;
    sprintf(cmd,"compile.cmd work%u workspace App %s >build\\work%u\\output.txt 2>&1",id,(debug || config->symbols)?"/DEBUG:FULL /INCREMENTAL:NO":"",id);
    return system(cmd);
}

