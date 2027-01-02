/* Text search with optional case, whole words and regular expressions. The
   expression becomes a small program. Its choices are kept on a list of our
   own, so long lines cannot exhaust the stack, and a step limit ends
   expressions that would take forever. Text uses one CR per line. */
enum { M_CHAR, M_ANY, M_SET, M_SPLIT, M_JUMP, M_SAVE, M_MOVED, M_START, M_END, M_EDGE, M_INNER, M_DONE };
enum { M_CODE=3000, M_MARKS=20, M_LOOPS=60, M_STEPS=8000000 };
typedef struct { int kind,a,b; } Step;
static int findCase,findWord,findRegex;
static struct {
    wchar_t text[402]; Step code[M_CODE]; int used,at,groups,loops,work;
    PCWSTR error; int regex,icase,word,length;
} pat;
static int mark[M_MARKS+M_LOOPS];
static void emit(int kind,int a,int b) {
    if(pat.used>=M_CODE) { pat.error=L"This expression is too long."; return; }
    pat.code[pat.used++]=(Step){kind,a,b};
}
static void emit_before(int at,int kind,int a,int b) {
    if(pat.used>=M_CODE) { pat.error=L"This expression is too long."; return; }
    memmove(pat.code+at+1,pat.code+at,(size_t)(pat.used-at)*sizeof(Step)); pat.used++;
    pat.code[at]=(Step){kind,a,b};
}
static wchar_t escaped(wchar_t c) { return c=='n' || c=='r'?L'\r':c=='t'?L'\t':c; }
static int class_has(wchar_t name,wchar_t c) {
    int yes=towlower(name)=='d'?iswdigit(c)!=0:towlower(name)=='s'?iswspace(c)!=0:wordch(c);
    return iswupper(name)?!yes:yes;
}
static int is_class(wchar_t c) { return c && wcschr(L"dDsSwW",c)!=NULL; }
static int set_has(int i,int end,wchar_t c) {
    int not=pat.text[i]=='^',yes=0; if(not) i++;
    while(i<end && !yes) {
        wchar_t from=pat.text[i++];
        if(from=='\\') { from=pat.text[i++]; if(is_class(from)) { yes=class_has(from,c); continue; } from=escaped(from); }
        wchar_t to=from;
        if(i+1<end && pat.text[i]=='-') { i++; to=pat.text[i++]; if(to=='\\') to=escaped(pat.text[i++]); }
        yes=(c>=from && c<=to) || (pat.icase && ((towlower(c)>=from && towlower(c)<=to) || (towupper(c)>=from && towupper(c)<=to)));
    }
    return yes!=not;
}
static void parse_choice(int depth);
static void parse_atom(int depth) {
    wchar_t c=pat.text[pat.at++];
    if(++pat.work>20000) { pat.error=L"This expression is too long."; return; }
    if(c=='.') emit(M_ANY,0,0);
    else if(c=='^') emit(M_START,0,0);
    else if(c=='$') emit(M_END,0,0);
    else if(c=='(') {
        int group=-1;
        if(pat.text[pat.at]=='?' && pat.text[pat.at+1]==':') pat.at+=2;
        else if(pat.text[pat.at]=='?') { pat.error=L"Groups that start with (? are not supported. Use (?: or a plain group."; return; }
        else group=++pat.groups;
        if(depth>30) { pat.error=L"Too many groups inside each other."; return; }
        if(group>0 && group<10) emit(M_SAVE,2*group,0);
        parse_choice(depth+1); if(pat.error) return;
        if(pat.text[pat.at]!=')') { pat.error=L"A closing parenthesis ) is missing."; return; }
        pat.at++; if(group>0 && group<10) emit(M_SAVE,2*group+1,0);
    } else if(c=='[') {
        int from=pat.at; if(pat.text[pat.at]=='^') pat.at++;
        if(pat.text[pat.at]==']') { pat.error=L"Write a character between [ and ]."; return; }
        while(pat.text[pat.at] && pat.text[pat.at]!=']') { if(pat.text[pat.at]=='\\' && pat.text[pat.at+1]) pat.at++; pat.at++; }
        if(!pat.text[pat.at]) { pat.error=L"A closing bracket ] is missing."; return; }
        emit(M_SET,from,pat.at++);
    } else if(c=='\\') {
        c=pat.text[pat.at]; if(!c) { pat.error=L"Write a character after the last \\."; return; }
        pat.at++;
        if(c=='b' || c=='B') emit(c=='b'?M_EDGE:M_INNER,0,0);
        else if(is_class(c)) emit(M_SET,pat.at-2,pat.at);
        else emit(M_CHAR,escaped(c),0);
    } else if(wcschr(L"*+?",c)) pat.error=L"* + and ? need something in front of them that repeats.";
    else emit(M_CHAR,c,0);
}
static int parse_count(int *low,int *high) {
    PCWSTR p=pat.text+pat.at; wchar_t *end;
    if(*p=='*' || *p=='+' || *p=='?') { *low=*p=='+'; *high=*p=='?'?1:-1; pat.at++; return 1; }
    if(*p!='{' || !iswdigit(p[1])) return 0;
    long a=wcstol(p+1,&end,10),b=a;
    if(*end==',') { PCWSTR next=end+1; b=iswdigit(*next)?wcstol(next,&end,10):-1; if(b<0) end++; }
    if(*end!='}') return 0;
    pat.at=(int)(end+1-pat.text);
    if(a>200 || b>200) pat.error=L"Repeat something 200 times at most.";
    else if(b>=0 && b<a) pat.error=L"The second number in { } must not be smaller than the first.";
    *low=(int)a; *high=(int)b; return 1;
}
static void parse_choice(int depth) {
    int start=pat.used;
    while(!pat.error && pat.text[pat.at] && pat.text[pat.at]!='|' && pat.text[pat.at]!=')') {
        int from=pat.at,group=pat.groups,base=pat.used,low,high,after;
        parse_atom(depth); if(pat.error) return;
        if(!parse_count(&low,&high) || pat.error) continue;
        int lazy=pat.text[pat.at]=='?'; if(lazy) pat.at++;
        after=pat.at; int last=pat.groups; pat.used=base;
        /* Repetitions are written out one after the other. */
        for(int i=0;i<(high<0?low+1:high) && !pat.error;i++) {
            int at=pat.used; pat.at=from; pat.groups=group;
            if(high<0 && i==low) {
                int loop=M_MARKS+pat.loops++; if(pat.loops>M_LOOPS) { pat.error=L"This expression is too long."; return; }
                emit(M_SAVE,loop,0); parse_atom(depth); emit(M_MOVED,loop,0); if(pat.error) return;
                int size=pat.used-at; emit_before(at,M_SPLIT,lazy?size+2:1,lazy?1:size+2); emit(M_JUMP,-(size+1),0);
            } else {
                parse_atom(depth); if(pat.error) return;
                if(i>=low) { int size=pat.used-at; emit_before(at,M_SPLIT,lazy?size+1:1,lazy?1:size+1); }
            }
        }
        pat.at=after; pat.groups=last;
        if(!pat.error && pat.text[pat.at] && wcschr(L"*+?",pat.text[pat.at])) { pat.error=L"Put a group ( ) around the part before repeating it again."; return; }
    }
    if(!pat.error && pat.text[pat.at]=='|') {
        pat.at++; emit_before(start,M_SPLIT,1,pat.used-start+2);
        int jump=pat.used; emit(M_JUMP,0,0); if(pat.error) return;
        parse_choice(depth); if(!pat.error) pat.code[jump].a=pat.used-jump;
    }
}
/* Returns what is wrong with the search text, or NULL. */
static PCWSTR match_prepare(PCWSTR query) {
    memset(&pat,0,sizeof pat); wcscpy_s(pat.text,400,query);
    pat.regex=findRegex; pat.icase=!findCase; pat.word=findWord; pat.length=(int)wcslen(pat.text);
    if(!pat.length) return L"";
    if(pat.regex) {
        parse_choice(0);
        if(!pat.error && pat.text[pat.at]==')') pat.error=L"There is a ) without a (.";
        emit(M_DONE,0,0);
    }
    return pat.error;
}
static int line_start(const wchar_t *t,int at) { return !at || t[at-1]=='\r'; }
static int word_edge(const wchar_t *t,int n,int at) { return (at && wordch(t[at-1]))!=(at<n && wordch(t[at])); }
typedef struct { int code,pos,slot; } Choice;
/* 1 match, 0 none, -1 too much work. */
static int run_match(const wchar_t *t,int n,int at,int *steps) {
    static Choice *stack; static int room; int depth=0,pc=0,pos=at;
    for(int i=0;i<M_MARKS+M_LOOPS;i++) mark[i]=-1;
    for(;;) {
        const Step *s=pat.code+pc; int ok=1;
        if(--*steps<0) return -1;
        if(depth+2>room) {
            if(room>=4000000) return -1;
            Choice *more=realloc(stack,(size_t)(room?2*room:4096)*sizeof *more); if(!more) return -1;
            stack=more; room=room?2*room:4096;
        }
        switch(s->kind) {
        case M_CHAR: ok=pos<n && (t[pos]==s->a || (pat.icase && towlower(t[pos])==towlower((wchar_t)s->a))); pos++; pc++; break;
        case M_ANY: ok=pos<n && t[pos]!='\r'; pos++; pc++; break;
        case M_SET: ok=pos<n && set_has(s->a,s->b,t[pos]); pos++; pc++; break;
        case M_SPLIT: stack[depth++]=(Choice){pc+s->b,pos,-1}; pc+=s->a; break;
        case M_JUMP: pc+=s->a; break;
        case M_SAVE: stack[depth++]=(Choice){0,mark[s->a],s->a}; mark[s->a]=pos; pc++; break;
        case M_MOVED: ok=mark[s->a]!=pos; pc++; break;
        case M_START: ok=line_start(t,pos); pc++; break;
        case M_END: ok=pos==n || t[pos]=='\r'; pc++; break;
        case M_EDGE: case M_INNER: ok=word_edge(t,n,pos)==(s->kind==M_EDGE); pc++; break;
        default:
            ok=!pat.word || (pos>at && word_edge(t,n,at) && word_edge(t,n,pos));
            if(ok) { mark[0]=at; mark[1]=pos; return 1; }
        }
        if(ok) continue;
        for(;;) {
            if(!depth) return 0;
            Choice c=stack[--depth];
            if(c.slot>=0) { mark[c.slot]=c.pos; continue; }
            pc=c.code; pos=c.pos; break;
        }
    }
}
/* The first match that starts between two places. mark[0] and mark[1] hold
   its ends. Plain characters at the start are compared before anything else,
   so millions of lines take a moment. */
static int match_between(const wchar_t *t,int n,int from,int last) {
    int steps=M_STEPS,first_=pat.regex?pat.code->kind==M_CHAR?pat.code->a:-1:*pat.text;
    wchar_t low=(wchar_t)(pat.icase && first_>=0?towlower((wchar_t)first_):first_),high=(wchar_t)(pat.icase && first_>=0?towupper((wchar_t)first_):first_);
    for(int at=max(from,0);at<=last;at++) {
        if(first_>=0) { while(at<n && t[at]!=low && t[at]!=high) at++; if(at>=n || at>last) return 0; }
        else if(pat.regex && !(at&1023)) steps=M_STEPS;
        if(pat.regex) { int r=run_match(t,n,at,&steps); if(r) return r; continue; }
        int q=pat.length; if(at+q>n) return 0;
        if(pat.icase?towlower(t[at])!=towlower(*pat.text) || _wcsnicmp(t+at,pat.text,(size_t)q):wcsncmp(t+at,pat.text,(size_t)q)) continue;
        if(pat.word && ((at && wordch(t[at-1]) && wordch(t[at])) || (at+q<n && wordch(t[at+q]) && wordch(t[at+q-1])))) continue;
        mark[0]=at; mark[1]=at+q; return 1;
    }
    return 0;
}
static int match_next(const wchar_t *t,int n,int from) { return match_between(t,n,from,n); }
/* Writes the replacement of the last match. $0 to $9 insert parts of it. */
static int match_expand(const wchar_t *t,PCWSTR with,wchar_t *out,int room) {
    int used=0;
    for(PCWSTR p=with;*p;p++) {
        const wchar_t *part=p; int size=1; wchar_t c;
        if(pat.regex && *p=='$' && iswdigit(p[1])) {
            int g=*++p-'0'; part=t+max(0,mark[2*g]); size=mark[2*g]<0 || mark[2*g+1]<0?0:mark[2*g+1]-mark[2*g];
        } else if(pat.regex && *p=='$' && p[1]=='$') part=++p;
        else if(pat.regex && *p=='\\' && p[1]) { c=escaped(*++p); part=&c; }
        if(used+size>=room) return -1;
        wmemcpy(out+used,part,(size_t)size); used+=size;
    }
    out[used]=0; return used;
}
/* The whole text with every match replaced. Counts the matches, or says -1
   when the search gave up and -2 without enough memory. */
static wchar_t *match_replace_all(const wchar_t *t,int n,PCWSTR with,int *count,int *length) {
    int at=0,copied=0,used=0,r,room=n+4096; wchar_t *out=malloc((size_t)room*sizeof *out); *count=0;
    while(out && at<=n && (r=match_next(t,n,at))!=0) {
        if(r<0) { free(out); *count=-1; return NULL; }
        int from=mark[0],to=mark[1],add;
        for(;;) {
            add=used+from-copied<room?match_expand(t,with,out+used+from-copied,room-used-(from-copied)):-1; if(add>=0) break;
            if(room>INT_MAX/4) { free(out); *count=-2; return NULL; }
            room+=room/2+from-copied; wchar_t *more=realloc(out,(size_t)room*sizeof *more); if(!more) { free(out); *count=-2; return NULL; } out=more;
        }
        wmemcpy(out+used,t+copied,(size_t)(from-copied)); used+=from-copied+add; copied=to; ++*count;
        at=to>from?to:to+1;
    }
    wchar_t *more=out?realloc(out,((size_t)used+(size_t)(n-copied)+1)*sizeof *more):NULL; if(!more) { free(out); *count=-2; return NULL; }
    wmemcpy(more+used,t+copied,(size_t)(n-copied)); *length=used+n-copied; more[*length]=0; return more;
}
