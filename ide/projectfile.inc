/* A project is one text file, for example Booking.visualc. It holds the
   settings and names every other file, which all stand in the same folder:

       name = Booking
       form = Booking.form         the window, with Booking.c and
                                   Booking.state.h beside it
       source = helper.c

   Programs without windows have code and header in place of form. A # at the
   start of a line begins a comment. */
static const struct { PCWSTR key; size_t at; PCWSTR words; } projectRows[]={
    {L"type",offsetof(Settings,kind),L"window|console|dll|service|library"},
    {L"theme",offsetof(Settings,theme),L"windows|light|dark"},
    {L"optimize",offsetof(Settings,optimize),L"speed|size|none"},
    {L"warnings",offsetof(Settings,warn),L"high|standard"},
    {L"warnings are errors",offsetof(Settings,strict),L"no|yes"},
    {L"debug symbols",offsetof(Settings,symbols),L"no|yes"}
};
typedef struct {
    Settings settings; int count,start,line; /* line is the first bad one. */
    wchar_t (*forms)[MAX_PATH],files[4096];
} ProjectFile;
static PCWSTR leaf_of(PCWSTR file) { PCWSTR s=wcsrchr(file,L'\\'); return s?s+1:file; }
static PCWSTR word_at(PCWSTR words,int i,int *n) {
    for(;i && *words;i--) { words+=wcscspn(words,L"|"); words+=*words!=0; }
    *n=(int)wcscspn(words,L"|"); return words;
}
/* Files without a name of their own are called like the project. */
static void usual_stem(wchar_t *out,PCWSTR base,int n) {
    wcscpy_s(out,MAX_PATH,leaf_of(base)); wchar_t *dot=wcsrchr(out,L'.'); if(dot) *dot=0;
    if(n) swprintf_s(out+wcslen(out),MAX_PATH-wcslen(out),L".Form%d",n+1);
}
static void form_stem(wchar_t *out,PCWSTR base,int n) {
    if(*pages[n].file) wcscpy_s(out,MAX_PATH,pages[n].file); else usual_stem(out,base,n);
}
static int part_path(wchar_t *dest,PCWSTR base,PCWSTR stem,int kind,int part) {
    size_t n=(size_t)(leaf_of(base)-base); PCWSTR end=part==2 && kind?L".h":ext[part];
    if(n+wcslen(stem)+wcslen(end)>=MAX_PATH-24) { *dest=0; return 0; }
    wmemcpy(dest,base,n); wcscpy(dest+n,stem); wcscat(dest,end); return 1;
}
static int file_for(wchar_t *dest,PCWSTR base,int n,int i) {
    wchar_t stem[MAX_PATH]; form_stem(stem,base,n); return part_path(dest,base,stem,settings.kind,i);
}
/* Removing a form can move another one onto a name that is in use. */
static void settle_names(PCWSTR base) {
    wchar_t a[MAX_PATH],b[MAX_PATH]; int own=0;
    for(int i=0;i<forms;i++) own|=*pages[i].file;
    for(int i=0;own && i<forms;i++) {
        form_stem(a,base,i);
        for(int j=0;j<i;j++) { form_stem(b,base,j); if(!_wcsicmp(a,b)) { for(int k=0;k<forms;k++) *pages[k].file=0; return; } }
    }
}
static wchar_t *project_source(PCWSTR base) {
    static wchar_t *out; static size_t room; size_t needed=1500+(size_t)(forms+extraCount)*(MAX_PATH+12),n; wchar_t stem[MAX_PATH]; int length;
    if(needed>room) { wchar_t *more=realloc(out,needed*sizeof *more); if(!more) return NULL; out=more; room=needed; }
    n=swprintf_s(out,room,L"# A VisualC project. Open this file with VisualC.\r\n\r\nname = %s\r\nversion = %d.%d.%d\r\n",settings.name,settings.major,settings.minor,settings.patch);
    for(size_t i=0;i<_countof(projectRows);i++) {
        PCWSTR word=word_at(projectRows[i].words,*(const int *)((const char *)&settings+projectRows[i].at),&length);
        n+=swprintf_s(out+n,room-n,L"%s = %.*s\r\n",projectRows[i].key,length,word);
    }
    n+=swprintf_s(out+n,room-n,L"\r\n");
    for(int i=0;i<forms;i++) {
        form_stem(stem,base,i);
        n+=settings.kind?swprintf_s(out+n,room-n,L"code = %s.c\r\nheader = %s.h\r\n",stem,stem):swprintf_s(out+n,room-n,L"form = %s.form\r\n",stem);
    }
    if(!settings.kind) { form_stem(stem,base,first-1); n+=swprintf_s(out+n,room-n,L"start = %s.form\r\n",stem); }
    for(int i=0;i<extraCount;i++) n+=swprintf_s(out+n,room-n,L"source = %s\r\n",extras[i].name);
    return out;
}
static int valid_extra(PCWSTR name);
/* Takes the name without its ending. Every file stays in the folder. */
static int listed_stem(wchar_t *out,PCWSTR value,PCWSTR end) {
    size_t n=wcslen(value),e=wcslen(end);
    if(n<=e || n>=MAX_PATH || _wcsicmp(value+n-e,end) || wcspbrk(value,L"\\/:*?\"<>|") || *value=='.') return 0;
    wcscpy(out,value); out[n-e]=0; return 1;
}
static int add_listed(ProjectFile *p,PCWSTR stem) {
    for(int i=0;i<p->count;i++) if(!_wcsicmp(p->forms[i],stem)) return 0;
    if(!(p->count&(p->count-1)) || !p->forms) {
        void *more=realloc(p->forms,(size_t)max(1,p->count*2)*sizeof *p->forms); if(!more) return 0;
        p->forms=more;
    }
    wcscpy(p->forms[p->count++],stem); return 1;
}
static wchar_t *trimmed(wchar_t *s) {
    s+=wcsspn(s,L" \t"); size_t n=wcslen(s); while(n && (s[n-1]==' ' || s[n-1]=='\t')) s[--n]=0; return s;
}
static int project_row(ProjectFile *p,PCWSTR key,PCWSTR value,wchar_t *start,wchar_t *header) {
    wchar_t stem[MAX_PATH]; Settings *s=&p->settings;
    if(!_wcsicmp(key,L"name")) { if(wcslen(value)>48 || !valid_export(value)) return 0; wcscpy(s->name,value); return 1; }
    if(!_wcsicmp(key,L"version")) {
        wchar_t extra; if(value[wcsspn(value,L"0123456789.")]) return 0;
        return swscanf(value,L"%5d.%5d.%5d%lc",&s->major,&s->minor,&s->patch,&extra)==3 && s->major<=65535 && s->minor<=65535 && s->patch<=65535;
    }
    if(!_wcsicmp(key,L"form")) return listed_stem(stem,value,L".form") && add_listed(p,stem);
    if(!_wcsicmp(key,L"code")) return !p->count && listed_stem(stem,value,L".c") && add_listed(p,stem);
    if(!_wcsicmp(key,L"header")) return listed_stem(header,value,L".h");
    if(!_wcsicmp(key,L"start")) return listed_stem(start,value,L".form");
    if(!_wcsicmp(key,L"source")) {
        if(!valid_extra(value) || wcslen(p->files)+wcslen(value)+2>_countof(p->files)) return 0;
        wcscat(p->files,value); wcscat(p->files,L"|"); return 1;
    }
    for(size_t i=0;i<_countof(projectRows);i++) if(!_wcsicmp(key,projectRows[i].key)) {
        int n; PCWSTR word;
        for(int j=0;*(word=word_at(projectRows[i].words,j,&n));j++)
            if(wcslen(value)==(size_t)n && !_wcsnicmp(word,value,n)) { *(int *)((char *)s+projectRows[i].at)=j; return 1; }
        return 0;
    }
    return 0;
}
/* Returns 0 with the number of the bad line, or 0 in line when files that
   belong together are missing. */
static int read_project(wchar_t *text,ProjectFile *p) {
    wchar_t start[MAX_PATH]=L"",header[MAX_PATH]=L""; int line=0;
    *p=(ProjectFile){.settings={0,1,L"Application",0,0,0,1},.start=1};
    for(wchar_t *row=text,*next;row;row=next) {
        next=wcschr(row,'\n'); if(next) *next++=0;
        row[wcscspn(row,L"\r")]=0; line++; row=trimmed(row);
        if(!*row || *row=='#') continue;
        wchar_t *value=wcschr(row,'='); if(!value) { p->line=line; return 0; }
        *value++=0; row=trimmed(row);
        if(!project_row(p,row,trimmed(value),start,header)) { p->line=line; return 0; }
    }
    if(!p->count) return 0;
    if(p->settings.kind) return p->count==1 && !*start && !_wcsicmp(header,p->forms[0]);
    if(*header) return 0;
    if(*start) {
        for(p->start=1;p->start<=p->count && _wcsicmp(p->forms[p->start-1],start);) p->start++;
        if(p->start>p->count) return 0;
    }
    return 1;
}
/* Version 0.2.0 kept the settings in the first form. */
static int read_old_project(PCWSTR base,ProjectFile *p) {
    wchar_t *buf=read_layout(base),*tail=buf?wcschr(buf,L'|'):NULL,stem[MAX_PATH]; Settings *s=&p->settings; int count=0;
    *p=(ProjectFile){.settings={0,1,L"Application",0,0,0,1},.start=1};
    if(!tail || swscanf(tail,L"|1 %*d %*d %*d %*d %d %d %d %d %48ls %d %d %d %d %d %d",&count,&p->start,&s->optimize,&s->strict,s->name,&s->theme,&s->warn,&s->symbols,&s->major,&s->minor,&s->patch)<2 ||
        count<1 || count>9999 || p->start<1 || p->start>count || (unsigned)s->theme>2 || (unsigned)s->warn>1 || (unsigned)s->symbols>1 || (unsigned)s->optimize>2 || (unsigned)s->strict>1 ||
        (unsigned)s->major>65535 || (unsigned)s->minor>65535 || (unsigned)s->patch>65535 || !valid_export(s->name)) return 0;
    for(int i=0;i<count;i++) { usual_stem(stem,base,i); if(!add_listed(p,stem)) return 0; }
    return 1;
}
