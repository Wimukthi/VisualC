/* Writing code: completion, indentation and the numbers beside the text. */
static int completeStart;
static int caret(void) { return shown_code()->caret; }
static int breakpoint_row(void) { return 1+row_of(shown_code(),caret()); }
/* The start of a line, counted from 1, or -1. */
static int row_start(int row) { const Code *c=shown_code(); return row>0 && row<=c->lines?begin_of(c,row-1):-1; }
static const wchar_t keywords[]=L" auto bool break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while wchar_t size_t Main MainState UiControl NULL ";
static void load_palette(void) { palette_of(&options,GetRValue(back)<128,back,ink,code); }
static void highlight(void) { if(view && app->source) InvalidateRect(app->source,NULL,FALSE); }
/* Up to these lengths the compiler follows the typing. Beyond them it works
   when it is asked, because it needs seconds and a lot of memory. */
enum { HEAVY=2000000, CHECKED_LIVE=5000000 };
#include "semantic.inc"
static Problem problems[PROBLEMS];
static int problems_here(void);
static int finding;
#include "code.inc"
#include "match.inc"
#include "find.inc"
static void editor_font(void) {
    static HFONT font; HFONT next=CreateFontW(-dip(options.editorSize),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,options.face);
    if(!next) return;
    for(int i=0;i<3;i++) if(editors[i]) SendMessageW(editors[i],WM_SETFONT,(WPARAM)next,FALSE);
    DeleteObject(font); font=next;
}
/* Ctrl and the wheel change the size of the code. */
static void editor_size(int step) {
    Options o=options; o.editorSize=(DWORD)((int)o.editorSize+step); DWORD wanted=o.editorSize; clean_options(&o); if(o.editorSize!=wanted) return;
    options.editorSize=wanted; editor_font(); damage_gutter(); wchar_t text[60]; swprintf_s(text,60,L"Code size %lu",wanted); note(text);
}
/* A line with a breakpoint is 1, the line where the program waits is 2. */
static int row_mark(int line) {
    if(view!=1) return 0;
    if(session.paused && session.page==active && session.line==line+1) return 2;
    for(int j=0;j<nbreak;j++) if(breaks[j].page==active && breaks[j].line==line+1) return 1;
    return 0;
}
static void reset_editor(void) {
    close_find(); revision++; textVersion++; forget_problems();
    KillTimer(frame,45); KillTimer(frame,47);
}
static void suggest(PCWSTR name,PCWSTR prefix,int length) {
    if (!name[0] || wcslen(name)<=(size_t)length || wcslen(name)>100 || _wcsnicmp(name,prefix,length) || !name[length]) return;
    if (SendMessageW(completion,LB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)name)==LB_ERR)
        SendMessageW(completion,LB_ADDSTRING,0,(LPARAM)name);
}
static void complete(int force) {
    if (!view || (!force && GetFocus()!=app->source)) { ShowWindow(completion,SW_HIDE); return; }
    /* Only the text around the caret is read. */
    static wchar_t near_[12400]; const Code *c=shown_code(); int pos=caret(),base=max(0,pos-8200),n=copy_text(c,base,pos+4100,near_),at=pos-base,start=at;
    if (at && near_[at-1]=='(') {
        int word=at-1; wchar_t name[64],text[500];
        while(word && wordch(near_[word-1])) word--;
        swprintf_s(name,64,L"%.*s",min(63,at-1-word),near_+word);
        const struct FunctionHelp *f=function_help(name);
        if(f) { swprintf_s(text,500,L"%s    •    %s",f->syntax,f->help); note(text); }
    }
    if(!force && at && (near_[at-1]=='(' || near_[at-1]==',')) {
        ShowWindow(completion,SW_HIDE);
        Analysis *a=c->size>HEAVY?NULL:analysis_input(VC_PARAMS,pos,pos);
        if(a) schedule_analysis(a);
        return;
    }
    while (start && wordch(near_[start-1])) start--;
    PCWSTR prefix=near_+start; int len=at-start;
    int member=start>=6 && !wcsncmp(prefix-6,L"form->",6);
    int state=start>=6 && !wcsncmp(prefix-6,L"state.",6);
    int deref=(start && prefix[-1]=='.') || (start>1 && prefix[-2]=='-' && prefix[-1]=='>');
    if (!force && !deref && !member && !state && len<2) { ShowWindow(completion,SW_HIDE); return; }
    semanticRows=0; revision++;
    completeStart=base+start;
    Analysis *request=c->size>HEAVY && !force?NULL:analysis_input(VC_COMPLETE,pos,completeStart);
    if (request) schedule_analysis(request);
    SendMessageW(completion,WM_SETREDRAW,FALSE,0);
    SendMessageW(completion,LB_RESETCONTENT,0,0);
    if (member) {
        for (int i=0;i<doc.count;i++) suggest(doc.controls[i].name,prefix,len);
        suggest(L"state",prefix,len);
    } else if (!deref || state) {
        if (!state) {
            for(size_t j=0;j<_countof(functionHelp);j++) if(fits_project(functionHelp[j].name)) suggest(functionHelp[j].name,prefix,len);
            PCWSTR api[]={L"form",L"Main",L"MainState",L"String",L"Date",L"True",L"False",L"vcCrLf",L"vcTab",L"vcYesNo",L"vcOKCancel",L"vcQuestion",L"vcExclamation",L"vcCritical",L"vcInformation",L"vcYes",L"vcNo"};
            for (int j=0;j<(int)_countof(api);j++) if(j>2 || !plain()) suggest(api[j],prefix,len);
            wchar_t kw[512],*ctx; wcscpy(kw,keywords);
            for (wchar_t *p=wcstok_s(kw,L" ",&ctx);p;p=wcstok_s(NULL,L" ",&ctx)) suggest(p,prefix,len);
            for (int j=0;j<doc.count;j++) if (doc.controls[j].event[0]!='-') suggest(doc.controls[j].event,prefix,len);
        }
        PCWSTR scan=state?source[1]:near_;
        int scanLimit=state?min(64000,(int)wcslen(scan)):n;
        for (int i=0;i<scanLimit && scan[i];) {
            if (!wordch(scan[i])) { i++; continue; }
            int a=i; while (wordch(scan[i])) i++;
            if (i-a>80 || iswdigit(scan[a]) || (state && scan[i]!=';' && scan[i]!='[')) continue;
            wchar_t word[82]; swprintf_s(word,82,L"%.*s",i-a,scan+a); suggest(word,prefix,len);
        }
    }
    int rows=(int)SendMessageW(completion,LB_GETCOUNT,0,0);
    SendMessageW(completion,WM_SETREDRAW,TRUE,0);
    if (!rows) {
        ShowWindow(completion,SW_HIDE);
        return;
    }
    display_choices(pos,rows);
}
/* The status line describes the highlighted name. */
static void describe_choice(int index) {
    wchar_t name[128]=L"",text[500]; if(index<0) return;
    if(SendMessageW(completion,LB_GETTEXTLEN,(WPARAM)index,0)<128) SendMessageW(completion,LB_GETTEXT,(WPARAM)index,(LPARAM)name);
    const struct FunctionHelp *f=function_help(name);
    if(f) { swprintf_s(text,500,L"%s    •    %s",f->syntax,f->help); note(text); }
    else if(index<semanticRows) note(signatures[index]);
}
static int functions_included(void);
static int add_include(void);
static void accept_completion(void) {
    int index=(int)SendMessageW(completion,LB_GETCURSEL,0,0);
    if (index<0) return;
    wchar_t word[128]; SendMessageW(completion,LB_GETTEXT,index,(LPARAM)word);
    int end=caret();
    if(end<completeStart) { ShowWindow(completion,SW_HIDE); return; }
    SetFocus(app->source);
    const struct FunctionHelp *f=function_help(word);
    if(f && wcsncmp(word,L"ui_",3) && view!=2 && hostFile<0) {
        if(!functions_included()) { int moved=add_include(); completeStart+=moved; end+=moved; }
    }
    SendMessageW(app->source,EM_SETSEL,completeStart,end);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)word);
    ShowWindow(completion,SW_HIDE);
}
static int completion_key(int key) {
    if (!IsWindowVisible(completion)) return 0;
    if (key==VK_UP || key==VK_DOWN) {
        int index=(int)SendMessageW(completion,LB_GETCURSEL,0,0);
        int count=(int)SendMessageW(completion,LB_GETCOUNT,0,0);
        index=clamp(index+(key==VK_UP?-1:1),0,count-1);
        SendMessageW(completion,LB_SETCURSEL,index,0);
        describe_choice(index); return 1;
    }
    if (key==VK_RETURN || key==VK_TAB) { accept_completion(); return 1; }
    if (key==VK_ESCAPE || key==VK_LEFT || key==VK_RIGHT || key==VK_HOME || key==VK_END || key==VK_PRIOR || key==VK_NEXT) {
        revision++; ShowWindow(completion,SW_HIDE);
    }
    return key==VK_ESCAPE;
}

/* A new line keeps the indentation above it and steps in after a brace.
   Replace the selection in one call, so a single undo removes it. */
static void new_line(void) {
    int n=editor_text(); CHARRANGE sel;
    SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&sel);
    int at=clamp(sel.cpMin,0,n),start=at,lead=0,tail=at;
    while(start && letter(start-1)!='\r') start--;
    while(start+lead<at && (letter(start+lead)==' ' || letter(start+lead)=='\t')) lead++;
    while(tail>start && letter(tail-1)==' ') tail--;
    int opens=tail>start && letter(tail-1)=='{';
    int closes=opens && clamp(sel.cpMax,0,n)<n && letter(clamp(sel.cpMax,0,n))=='}';
    lead=min(lead,200);
    wchar_t text[460]; int len=0;
    text[len++]='\r';
    for(int i=0;i<lead;i++) text[len++]=letter(start+i);
    if(opens) for(DWORD i=0;i<options.spaces;i++) text[len++]=' ';
    int caretAt=at+len;
    if(closes) { text[len++]='\r'; for(int i=0;i<lead;i++) text[len++]=letter(start+i); }
    text[len]=0;
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)text);
    if(closes) SendMessageW(app->source,EM_SETSEL,caretAt,caretAt);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
}
/* A closing brace on an otherwise empty line steps back out. */
static int close_block(void) {
    int n=editor_text(); CHARRANGE sel;
    SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&sel);
    int at=sel.cpMin,start=at;
    if(at!=sel.cpMax || at<(int)options.spaces || at>n) return 0;
    while(start && letter(start-1)!='\r') if(letter(--start)!=' ') return 0;
    if(at-start<(int)options.spaces) return 0;
    SendMessageW(app->source,EM_SETSEL,at-options.spaces,at);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)L"}");
    return 1;
}
/* Tab moves whole lines once the selection spans more than one. */
static int indent_lines(int out) {
    int n=editor_text(); CHARRANGE sel;
    SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&sel);
    int from=clamp(sel.cpMin,0,n),to=clamp(sel.cpMax,0,n),several=0;
    for(int i=from;i<to;i++) if(letter(i)=='\r') several=1;
    if(!several && !out) return 0;
    while(from && letter(from-1)!='\r') from--;
    if(to>from && letter(to-1)=='\r' && several) to--;
    while(to<n && letter(to)!='\r') to++;
    int len=0,step=(int)options.spaces,rows_=row_of(shown_code(),to)-row_of(shown_code(),from)+1; wchar_t *text=malloc(((size_t)(to-from)+(size_t)rows_*(size_t)step+1)*sizeof *text); if(!text) return 1;
    for(int i=from,fresh=1;i<to;) {
        if(fresh && out) { int k=0; while(k<step && i<to && letter(i)==' ') { i++; k++; } if(!k && i<to && letter(i)=='\t') i++; }
        else if(fresh && letter(i)!='\r') for(int k=0;k<step;k++) text[len++]=' ';
        fresh=0;
        if(i>=to) break;
        fresh=letter(i)=='\r'; text[len++]=letter(i++);
    }
    text[len]=0;
    if(len==to-from && !wcsncmp(text,codeText+from,(size_t)len)) { free(text); return 1; }
    SendMessageW(app->source,EM_SETSEL,from,to);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)text); free(text);
    if(several) SendMessageW(app->source,EM_SETSEL,from,from+len);
    return 1;
}
static void goto_line(int row) {
    int at=max(0,row_start(clamp(row,1,shown_code()->lines)));
    SendMessageW(app->source,EM_SETSEL,at,at);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    SetFocus(app->source);
}

/* Without numbers the margin keeps its marks and folding boxes. */
enum { NUMBER_ROOM=34 };
static int number_room(void) { int n=shown_code()->lines; return n>999999?30:n>99999?20:n>9999?10:0; }
static int gutter_width(void) { return uiEditor_gutter.w-(options.lineNumbers?-number_room():NUMBER_ROOM); }
static int problem_on(int row);
static void paint_gutter(HDC dc) {
    Code *c=shown_code(); const Slot *g=&uiEditor_gutter;
    int top=uiEditor_document.y+nav_height(),width=gutter_width(),foldX=width-18;
    COLORREF edge=blend(code[CODE_TEXT],code[CODE_BACK],6),quiet=blend(code[CODE_TEXT],code[CODE_BACK],50);
    box(dc,g->x,g->y,cw-g->x,ch-g->y,code[CODE_BACK]);
    box(dc,g->x,g->y,width,ch+g->h-uiEditorHeight,edge);
    box(dc,g->x+width-2,g->y,1,ch+g->h-uiEditorHeight,blend(code[CODE_TEXT],code[CODE_BACK],18));
    lay_rows(c);
    for(int i=0;i<rowCount;i++) {
        int line_=rows[i].line,row=line_+1,y=top+logical(rows[i].y)+(logical(rowHigh)-18)/2;
        if(y>=ch) break;
        if(rows[i].from!=begin_of(c,line_)) continue; /* A wrapped line has one number. */
        wchar_t number[16]; swprintf_s(number,16,L"%d",row);
        int mark=row_mark(line_),here=line_==navLine;
        if(mark==1) label(dc,0,y,20,18,L"●",RGB(238,80,95),1);
        if(options.lineNumbers) label(dc,15,y,38+number_room(),18,number,mark==2?blue:here?code[CODE_TEXT]:quiet,here?3:1);
        int folded=fold_at(c,line_)>=0;
        if(folded || opens_block(c,line_)>=0) {
            outline(dc,foldX,y+3,12,12,quiet);
            box(dc,foldX+3,y+8,6,2,code[CODE_TEXT]);
            if(folded) box(dc,foldX+5,y+6,2,6,code[CODE_TEXT]);
        }
        int bad=problem_on(row);
        if(bad) label(dc,0,y,20,18,L"!",bad>1?RGB(238,80,95):RGB(245,159,46),3);
        if(mark==2) label(dc,0,y,22,18,L"▶",RGB(237,177,47),1);
    }
}
static void click_gutter(int x,int y) {
    Code *c=shown_code(); int n=pos_at(c,0,dip(y-uiEditor_document.y-nav_height())),l=row_of(c,n);
    if(x>=gutter_width()-21) { if(fold_at(c,l)>=0 || opens_block(c,l)>=0) outline_action(0,begin_of(c,l)); return; }
    if(view!=1) { if(view==3) note(L"Set breakpoints in form source."); return; }
    SendMessageW(app->source,EM_SETSEL,n,n); SetFocus(app->source); toggle_breakpoint();
}
