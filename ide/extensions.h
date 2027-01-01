/* The editor and compiler share one directory scan. Numbered custom
   filenames keep their persistent identity, including older two-digit
   names. Native surfaces carry role metadata in their form header.
   Sort once and use dense indexes, even for very sparse file numbers. */
#pragma once
#include <io.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>
#include <errno.h>
enum { EXT_PANE=1, EXT_MENU, EXT_BAR, EXT_COMMAND, EXT_DIALOG,
       EXT_ROOT, EXT_EDITOR, EXT_HEADINGS, EXT_CONTEXT, EXT_BASE=512 };
static const char *const extSuffix[]={"","Pane","Menu","Bar","Command"};
typedef struct {
    int kind,slot,role;
    char stem[64],key[64],title[256],alt;
} ExtFile;
typedef struct { ExtFile *items; int count,numbered; } Inventory;
static void ext_name(ExtFile *e,int slot,int kind) {
    e->slot=slot; e->role=-1; e->kind=kind;
    sprintf(e->stem,"Custom%02d%s",slot,extSuffix[kind]);
    sprintf(e->key,"custom%02d",slot);
}
static int file_order(const void *left,const void *right) {
    const ExtFile *a=left,*b=right;
    if(a->role<0 || b->role<0) {
        if((a->role<0)!=(b->role<0)) return a->role<0?-1:1;
        return (a->slot>b->slot)-(a->slot<b->slot);
    }
    if(a->kind!=b->kind) return a->kind-b->kind;
    return (a->role>b->role)-(a->role<b->role);
}
static int surface_info(ExtFile *e,const char *name) {
    size_t n=strlen(name);
    if(n<=5 || strcmp(name+n-5,".form")) return 0;
    if(n-5>=sizeof e->stem || strspn(name,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789")!=n-5) return -1;
    char path[96],line[640];
    sprintf(path,"ide/%s",name);
    FILE *f=fopen(path,"rb");
    if(!f) return -1;
    int ok=fgets(line,sizeof line,f)!=NULL;
    fclose(f);
    if(!ok || sscanf(line,"%255[^|]",e->title)!=1 || !strchr(line,'|')) return -1;
    if(!strncmp(name,"Custom",6) && name[6]>='0' && name[6]<='9') {
        char *end=NULL;
        errno=0;
        long value=strtol(name+6,&end,10);
        if(errno || value<0 || value>=INT_MAX) return -1;
        for(int k=EXT_PANE;k<=EXT_COMMAND;k++) {
            ext_name(e,(int)value,k);
            if(strlen(e->stem)==n-5 && !strncmp(e->stem,name,n-5)) return 1;
        }
        return -1;
    }
    const char *meta=strstr(strchr(line,'|')," @");
    if(!meta) return 0;
    char type[24];
    if(sscanf(meta+2,"%23s %d %63s %c",type,&e->role,e->key,&e->alt)<2 || e->role<0) return -1;
    static const char *const tags[]={"","pane","menu","bar","command","dialog","root","editor","headings","context"};
    for(int k=1;k<=EXT_CONTEXT;k++) if(!strcmp(type,tags[k])) e->kind=k;
    if(!e->kind || (e->alt && (e->alt<'A' || e->alt>'Z'))) return -1;
    memcpy(e->stem,name,n-5);
    return 1;
}
static int ext_scan(Inventory *out) {
    struct _finddata_t item;
    intptr_t h=_findfirst("ide/*.form",&item);
    if(h==-1) return 0;
    Inventory result={0};
    size_t capacity=0;
    int ok=1;
    do {
        ExtFile e={0};
        int found=surface_info(&e,item.name);
        if(!found) continue;
        if(found<0 || result.count>=INT_MAX-EXT_BASE-1) { ok=0; break; }
        if((size_t)result.count==capacity) {
            capacity=capacity?capacity*2:32;
            ExtFile *more=realloc(result.items,capacity*sizeof *more);
            if(!more) { ok=0; break; }
            result.items=more;
        }
        if(e.role<0) result.numbered++;
        result.items[result.count++]=e;
    } while(!_findnext(h,&item));
    _findclose(h);
    if(ok && result.count) {
        qsort(result.items,result.count,sizeof(ExtFile),file_order);
        for(int i=1;i<result.count;i++) if(!file_order(result.items+i-1,result.items+i)) ok=0;
    }
    if(!ok || !result.count) { free(result.items); return 0; }
    *out=result; return 1;
}
