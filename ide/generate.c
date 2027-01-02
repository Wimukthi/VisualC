/* Build-time compiler for the IDE's own forms. This tool is rebuilt from the
   working tree before each self-build, so editing it also affects generation
   one. No form parsing, sorting or resource allocation on the UI paint path. */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command_ids.h"
#include "extensions.h"

enum { DOCK, DIALOG, HEADINGS, STRIP, POPUP, RECIPE, WINDOWPANE };
typedef struct {
    char kind[16], name[64], caption[900], command[112];
    int x,y,w,h,id,order,anchor,tool,action;
} Control;
typedef struct {
    const char *name;
    int type,number;
    char title[256];
    int width,height,count,role,kind; size_t capacity;
    Control *items;
} Surface;
static Inventory inventory;
static Surface *forms;
#define files (inventory.items)
#define formCount (inventory.count)
#define nCustom (inventory.numbered)
#define ROLE(form,kind,name,id) {#form,#kind,#name,id},
static const struct Role { const char *form,*kind,*name; int id; } roles[]={
#include "roles.def"
};
#undef ROLE
#define COMMAND(key,id,label,shortcut,help) {#key,id,label,shortcut},
static const struct Entry { const char *name; int id; const char *label,*key; } commands[]={
#include "commands.def"
};
#undef COMMAND
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define same(a,b) (!strcmp(a,b))
static FILE *header,*rc;
static Surface *active;
static struct Entry *userActions;

static void fail(const char *reason,const char *name) {
    fprintf(stderr,"ide/%s.form: %s (%s)\n",active->name,reason,name);
    exit(1);
}
static const struct Entry *entry(const Control *c) {
    for(size_t i=0;i<COUNT(commands);i++)
        if(same(c->command,commands[i].name)) return commands+i;
    for(int i=0;i<nCustom;i++) {
        if(!userActions[i].id || !same(c->command,files[i].key)) continue;
        if(active->type==RECIPE && files[i].kind==EXT_COMMAND)
            fail("Command steps must be native actions or visibility toggles",c->name);
        return userActions+i;
    }
    fail("Unknown command",c->name);
    return NULL;
}
/* Only captions become string literals. Never interpolate designer input
   as a C expression, file name, preprocessor directive or resource ID. */
static void quote(FILE *out,const char *text) {
    fputs(out==rc?"\"":"L\"",out);
    for(;*text;text++) {
        if(*text=='"') fputc(out==rc?'"':'\\',out);
        if(*text=='\\') fputc('\\',out);
        fputc(*text,out);
    }
    fputc('"',out);
}
/* Position orders commands. Break ties by document order so moving an
   overlapping item to the front gives deterministic results on both CRTs. */
static int compare(const void *a,const void *b) {
    const Control *p=a,*q=b;
    int delta=(active->type==POPUP || active->type==RECIPE || same(active->name,"Toolbox"))?p->y-q->y:p->x-q->x;
    return delta?delta:p->order-q->order;
}
static int by_name(const void *a,const void *b) {
    return strcmp(*(const char *const *)a,*(const char *const *)b);
}
static void load(Surface *s) {
    active=s;
    char path[128],line[2048];
    sprintf(path,"ide/%s.form",s->name);
    FILE *in=fopen(path,"rb");
    if(!in || !fgets(line,sizeof line,in) ||
       sscanf(line,"%255[^|]|1 %d %d",s->title,&s->width,&s->height)!=3 ||
       s->width<120 || s->height<100 || s->width>2400 || s->height>1600)
        fail("Missing form or invalid dimensions",path);
    while(fgets(line,sizeof line,in)) {
        line[strcspn(line,"\r\n")]=0;
        if(!*line || strchr("!.%",*line)) continue; /* Menus and properties belong to applications. */
        if((size_t)s->count==s->capacity) {
            size_t n=s->capacity?s->capacity*2:8;
            if(n>INT_MAX) fail("Too many controls",path);
            Control *p=realloc(s->items,n*sizeof *p);
            if(!p) fail("Out of memory",path);
            s->items=p; s->capacity=n;
        }
        Control *c=&s->items[s->count];
        *c=(Control){0};
        char flags[124],event[64]; int n=0;
        if(sscanf(line,"%15s %63s %d %d %d %d %123s %63s%n",c->kind,c->name,
           &c->x,&c->y,&c->w,&c->h,flags,event,&n)!=8 ||
           c->x<0 || c->y<0 || c->w<1 || c->h<1 || c->x>s->width-c->w ||
           c->y>s->height-c->h || strlen(line+n)>=sizeof c->caption)
            fail("Invalid control",line);
        /* A generated form must also reopen in the visual editor. */
        if(c->name[0]<'a' || c->name[0]>'z' ||
           c->name[strspn(c->name,"abcdefghijklmnopqrstuvwxyz0123456789_")])
            fail("Expected a lowercase designer identifier",c->name);
        strcpy(c->caption,line+n+(line[n]==' '));
        char *key=strchr(flags,':');
        if(key) {
            *key++=0;
            if(strlen(key)>=sizeof c->command) fail("Invalid command key",c->name);
            strcpy(c->command,key);
        }
        c->anchor=(strchr(flags,'x')?1:0)|(strchr(flags,'y')?2:0)|(strchr(flags,'b')?4:0);
        c->order=s->count++;
        /* The role table preserves existing WM_COMMAND IDs across reordering.
           Give extra dialog controls stable IDs in their own range. */
        c->id=1000+c->order;
        if(s->type==POPUP || s->type==STRIP || s->type==RECIPE) {
            if(same(c->kind,"Label")) c->id=0;
            else if(same(c->kind,"Button")) c->id=entry(c)->id;
            else fail("Use Button for commands or Label for separators",c->name);
        }
    }
    if(ferror(in) || fclose(in)) fail("Read failed",path);
    if(s->count>1) {
        const char **names=malloc((size_t)s->count*sizeof *names);
        if(!names) fail("Out of memory",path);
        for(int i=0;i<s->count;i++) names[i]=s->items[i].name;
        qsort(names,s->count,sizeof *names,by_name);
        for(int i=1;i<s->count;i++) if(same(names[i-1],names[i])) fail("Duplicate name",names[i]);
        free(names);
    }
    for(size_t i=0;i<COUNT(roles);i++) {
        const struct Role *r=roles+i;
        if(!same(r->form,s->name)) continue;
        int j=0;
        for(;j<s->count;j++) if(same(r->name,s->items[j].name) && same(r->kind,s->items[j].kind)) break;
        if(j==s->count) fail("Missing or changed required control",r->name);
        s->items[j].id=r->id;
    }
    /* Native renderer roles occupy ordinary slots. Unclaimed widgets
       on a specialized pane use the same native child factory as a new pane. */
    for(int j=0;j<s->count;j++) {
        Control *c=s->items+j;
        if(c->id<1000 || (s->type!=WINDOWPANE && s->type!=DOCK && s->type!=DIALOG)) continue;
        const char *kinds[]={"Button","Label","TextBox","CheckBox","Radio","ComboBox","ListBox","Edit","Frame"};
        int k=0;
        while(k<9 && !same(c->kind,kinds[k])) k++;
        if(k>=8 && s->type!=DIALOG) fail("Unsupported dock control",c->name);
        c->tool=k;
        if(!k || k==3 || k==4) {
            if(*c->command) c->action=entry(c)->id;
            else if(!k && s->type!=DIALOG) fail("Choose an action for this button",c->name);
        }
    }
    if(s->count && ((s->type>=HEADINGS && s->type!=WINDOWPANE) || same(s->name,"Toolbox"))) qsort(s->items,(size_t)s->count,sizeof(Control),compare);
}

/* The dialog designer uses two grid units per dialog unit. Windows applies
   the target monitor's dialog font metrics when creating the actual HWNDs.
   ComboBox height includes its drop-down, unlike the collapsed preview. */
static void dialog(const Surface *s) {
    fprintf(rc,"%d DIALOGEX 0,0,%d,%d\nSTYLE DS_SETFONT | DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN\nCAPTION ",s->number,(s->width+1)/2,(s->height+1)/2);
    quote(rc,s->title);
    fputs("\nFONT 10,\"Segoe UI\"\nBEGIN\n",rc);
    for(int i=0;i<s->count;i++) {
        const Control *c=s->items+i;
        const char *k=c->kind,*type=NULL,*style="";
        int owner=s->number==104 && (c->id==401 || c->id==402 || c->id==403 || c->id==407 || (c->id>=430 && c->id<439));
        if(owner) type="CONTROL";
        else if(same(k,"Label")) { type="LTEXT"; style=",SS_NOPREFIX"; }
        else if(same(k,"Button")) type=c->id==1 || c->id==6?"DEFPUSHBUTTON":"PUSHBUTTON";
        else if(same(k,"CheckBox")) type="AUTOCHECKBOX";
        else if(same(k,"Radio")) type="AUTORADIOBUTTON";
        else if(same(k,"Frame")) type="GROUPBOX";
        else if(same(k,"TextBox")) { type="EDITTEXT"; style=",ES_AUTOHSCROLL"; }
        else if(same(k,"Edit")) { type="EDITTEXT"; style=",ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | WS_VSCROLL"; }
        else if(same(k,"ListBox")) { type="LISTBOX"; style=strncmp(c->name,"icons",5)?",WS_VSCROLL | WS_TABSTOP":",WS_VSCROLL | WS_TABSTOP | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT"; }
        else if(same(k,"ComboBox")) { type="COMBOBOX"; style=",CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP"; }
        else fail("Unsupported dialog control",k);
        fprintf(rc,"    %s ",type);
        if(!same(type,"EDITTEXT") && !same(type,"COMBOBOX") && !same(type,"LISTBOX")) {
            quote(rc,c->caption); fputc(',',rc);
        }
        fprintf(rc,"%d,%s%d,%d,%d,%d%s\n",c->id,owner?"\"Static\",SS_OWNERDRAW,":"",
            c->x/2,c->y/2,(c->w+1)/2,same(k,"ComboBox")?120:(c->h+1)/2,style);
    }
    fputs("END\n",rc);
}
static void dock(const Surface *s) {
    fprintf(header,"enum { ui%sWidth=%d, ui%sHeight=%d };\n",s->name,s->width,s->name,s->height);
    for(int i=0;i<s->count;i++) {
        const Control *c=s->items+i;
        if(c->id>=1000) continue;
        fprintf(header,"static const Slot ui%s_%s={%d,%d,%d,%d,",s->name,c->name,c->x,c->y,c->w,c->h);
        quote(header,c->caption); fputs("};\n",header);
    }
    /* Generate the visual order separately from the control-type enum.
       Dragging a tool in the toolbox must never change its runtime type. */
    if(same(s->name,"Toolbox")) {
        fputs("static const struct ToolRow { int kind; const Slot *slot; } toolRows[]={",header);
        for(int i=0;i<s->count;i++) {
            const Control *c=s->items+i;
            if(c->id<1000 && !strncmp(c->name,"tool",4)) fprintf(header,"{%d,&uiToolbox_%s},",atoi(c->name+4),c->name);
        }
        fputs("};\n",header);
    }
}
static void popup(const Surface *s) {
    fprintf(header,"static const Action list%d[]={\n",s->number);
    for(int i=0;i<s->count;i++) {
        const Control *c=s->items+i;
        if(!c->id) { fprintf(header,"{-1,NULL,NULL,%d,0},\n",c->w); continue; }
        const struct Entry *e=entry(c);
        fprintf(header,"{%d,",c->id); quote(header,*c->caption?c->caption:e->label);
        fputc(',',header); quote(header,e->key); fprintf(header,",%d,%d},\n",c->w,c->h);
    }
    /* Never strand a pane after its Close button was used. Window also
       provides a way to invoke a recipe before it is assigned to a button. */
    if(same(s->name,"WindowMenu")) {
        int first=1;
        for(int i=0;i<nCustom;i++) if(userActions[i].id) {
            if(first) fputs("{-1},\n",header);
            first=0;
            fprintf(header,"{%d,",EXT_BASE+i); quote(header,files[i].title);
            fputs(",L\"\"},\n",header);
        }
    }
    fputs("{0}};\n",header);
}
/* Native headings use the order and widths from MenuBar.form. Other
   menus get a measured heading. Resolve by key, never by array position. */
static void headings(const Surface *s) {
    int context[2]={-1,-1};
    char *keys=calloc((size_t)s->count+1,1);
    if(!keys) exit(1);
    fputs("static const struct Menu menus[]={\n",header);
    for(int j=0;j<s->count;j++) {
        Control *c=s->items+j;
        int i=0;
        for(;i<formCount;i++) if(files[i].kind==EXT_MENU && !strcmp(files[i].key,c->name)) break;
        if(i==formCount) fail("Missing menu",c->name);
        keys[j]=files[i].alt?files[i].alt:' ';
        fputc('{',header); quote(header,c->caption); fprintf(header,",%d,list%d},\n",c->w,forms[i].number);
    }
    for(int i=0;i<formCount;i++) {
        if(files[i].kind==EXT_CONTEXT && (unsigned)files[i].role<2) context[files[i].role]=forms[i].number;
        if(files[i].kind!=EXT_MENU) continue;
        int j=0;
        for(;j<s->count;j++) if(!strcmp(s->items[j].name,files[i].key)) break;
        if(j==s->count) {
            fputc('{',header); quote(header,files[i].title);
            fprintf(header,",0,list%d},\n",forms[i].number);
        }
    }
    if(context[0]<0 || context[1]<0) fail("Missing context menu",s->name);
    fprintf(header,"{NULL,0,list%d},{NULL,0,list%d}};\nstatic const wchar_t menuKeys[]=L\"%s\";\n",context[0],context[1],keys);
    free(keys);
}

static int discover(void) {
    if(!ext_scan(&inventory)) { fprintf(stderr,"Conflicting or unreadable designer files\n"); return 0; }
    forms=calloc(formCount,sizeof *forms);
    userActions=calloc(formCount,sizeof *userActions);
    if(!forms || !userActions) return 0;
    for(int i=0;i<formCount;i++) {
        ExtFile *e=files+i;
        Surface *s=forms+i;
        s->name=e->stem; s->role=e->role; s->kind=e->kind;
        s->number=e->kind==EXT_DIALOG?e->role:EXT_BASE+i;
        switch(e->kind) {
        case EXT_PANE: s->type=WINDOWPANE; break;
        case EXT_MENU: case EXT_CONTEXT: s->type=POPUP; break;
        case EXT_BAR: s->type=STRIP; break;
        case EXT_COMMAND: s->type=RECIPE; break;
        case EXT_DIALOG: s->type=DIALOG; break;
        case EXT_HEADINGS: s->type=HEADINGS; break;
        default: s->type=DOCK; break;
        }
        if(i<nCustom && e->kind!=EXT_MENU)
            userActions[i]=(struct Entry){e->key,s->number,e->title,""};
    }
    for(int i=0;i<formCount;i++) load(forms+i);
    return 1;
}

/* Emit exactly the rows in the project. Native panes can have both
   specialized renderer slots and general-purpose bound child controls. */
static void emit_surfaces(void) {
    int panes=0,bars=0,buttons=0;
    for(int i=0;i<formCount;i++) {
        Surface *s=active=forms+i;
        if(s->type==DIALOG) dialog(s);
        if(s->type==DOCK || (s->type==WINDOWPANE && s->role>=0)) dock(s);
        if(s->type==POPUP || s->type==STRIP) {
            popup(s);
            if(same(s->name,"ProjectMenu")) fprintf(header,"#define projectActions list%d\n",s->number);
            continue;
        }
        fprintf(header,"static const ExtItem fields%d[]={\n",i);
        int count=0;
        for(int j=0;j<s->count;j++) {
            Control *c=s->items+j;
            if(s->type==HEADINGS || (s->type!=RECIPE && c->id<1000)) continue;
            int action=s->type==RECIPE?c->id:c->action;
            fprintf(header,"{%d,%d,%d,{%d,%d,%d,%d,",action,c->tool,c->anchor,c->x,c->y,c->w,c->h);
            quote(header,c->caption); fprintf(header,"},%d},\n",c->id);
            count++;
        }
        fputs("{0}};\n",header);
        if(s->type!=HEADINGS) s->count=count;
    }
    fprintf(header,"enum { surfaceCount=%d, numberedCount=%d };\n",formCount,nCustom);
    fputs("static const ExtSpec builtExtensions[]={\n",header);
    for(int i=0;i<formCount;i++) {
        Surface *s=forms+i;
        int k=s->kind,index=0;
        if(k==EXT_BAR) { buttons+=s->count; index=bars++; }
        if(k==EXT_PANE && s->role<0) index=panes++;
        fprintf(header,"{%d,%d,%d,{0,0,%d,%d,",k,index,s->count,s->width,s->height);
        quote(header,s->title);
        if(s->type==STRIP || s->type==POPUP) fprintf(header,"},NULL,list%d",s->number);
        else fprintf(header,"},fields%d,NULL",i);
        fprintf(header,",%d,%d},\n",s->role,files[i].slot);
    }
    fprintf(header,"};\nenum { customPaneCount=%d, customBarCount=%d, customButtonCount=%d };\n",panes,bars,buttons);
    for(int i=0;i<formCount;i++) if(forms[i].type==HEADINGS) headings(forms+i);
}
/* Optional C handlers are ordinary source files. The include names are
   built from numeric slots only. Keep dispatch separate from designer.h
   so user functions can use the complete IDE API at the end of Main.c. */
static int handlers(const char *target) {
    char path[256];
    int *present=calloc(formCount,sizeof *present);
    if(!present) return 0;
    sprintf(path,"%s/handlers.inc",target);
    FILE *out=fopen(path,"wb");
    if(!out) return 0;
    for(int i=0;i<nCustom;i++) if(files[i].kind==EXT_COMMAND) {
        sprintf(path,"ide/%s.inc",files[i].stem);
        if(!_access(path,0)) {
            present[i]=1;
            fprintf(out,"#include \"%s.inc\"\n",files[i].stem);
        }
    }
    fputs("static void designer_handler(int slot) {\n switch(slot) {\n",out);
    for(int i=0;i<nCustom;i++) if(present[i])
        fprintf(out," case %d: custom%02d_click(); break;\n",i,files[i].slot);
    fputs(" default: break;\n }\n}\n",out);
    free(present);
    int ok=!ferror(out);
    return !fclose(out) && ok;
}
int main(int argc,char **argv) {
    char path[256];
    if(argc!=2 || strlen(argv[1])>220) return 1;
    if(!discover() || !handlers(argv[1])) return 1;
    sprintf(path,"%s/designer.rc",argv[1]); rc=fopen(path,"wb");
    sprintf(path,"%s/designer.h",argv[1]); header=fopen(path,"wb");
    if(!rc || !header) return 1;
    emit_surfaces();
    for(int i=0;i<formCount;i++) free(forms[i].items);
    free(forms); free(userActions); free(files);
    return ferror(rc) || ferror(header) || fclose(rc) || fclose(header);
}


