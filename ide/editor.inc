/* Rich Edit uses one CR per line internally, while project files use CRLF. */
#include <tom.h>
static wchar_t codeText[CAP];
static int completeStart,paintedFrom,paintedThrough;
static int wordch(wchar_t c) { return iswalnum(c) || c=='_'; }
static int caret(void) {
    CHARRANGE r; SendMessageW(app->source,EM_EXGETSEL,0,(LPARAM)&r); return r.cpMax;
}
static int editor_text(void) {
    GETTEXTEX g={sizeof codeText,GT_DEFAULT,1200,NULL,NULL};
    return (int)SendMessageW(app->source,EM_GETTEXTEX,(WPARAM)&g,(LPARAM)codeText);
}
#include "folding.inc"
static void paint_range(int start,int end,COLORREF color,int background) {
    CHARRANGE r={start,end};
    CHARFORMAT2W cf={0}; cf.cbSize=sizeof cf;
    cf.dwMask=background?CFM_BACKCOLOR:CFM_COLOR;
    if (background) cf.crBackColor=color; else cf.crTextColor=color;
    SendMessageW(app->source,EM_EXSETSEL,0,(LPARAM)&r);
    SendMessageW(app->source,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&cf);
}
static const wchar_t keywords[]=L" auto bool break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while wchar_t size_t Main MainState UiControl NULL ";
static int lastBacks; /* One bit for each editor that shows the present background. */
static void load_palette(void) {
    palette_of(&options,GetRValue(back)<128,back,ink,code); lastBacks=0;
}
/* Give an editor the colors of the scheme before any text arrives. Rich Edit
   draws black text until the syntax colors reach it. */
static void base_format(int i) {
    HWND w=editors[i];
    if(!w || lastBacks>>i&1) return;
    lastBacks|=1<<i;
    ITextDocument *doc=suspend_format(w);
    CHARFORMAT2W cf={0}; cf.cbSize=sizeof cf; cf.dwMask=CFM_COLOR|CFM_BACKCOLOR;
    cf.crTextColor=code[CODE_TEXT]; cf.crBackColor=code[CODE_BACK];
    SendMessageW(w,EM_SETBKGNDCOLOR,0,code[CODE_BACK]);
    SendMessageW(w,EM_SETCHARFORMAT,SCF_DEFAULT,(LPARAM)&cf);
    SendMessageW(w,EM_SETCHARFORMAT,SCF_ALL,(LPARAM)&cf);
    resume_format(doc);
}
/* Start of a source row, counted from 1. Hidden blocks and word wrap make
   the rows on screen differ from the rows of the file. */
static int row_start(int row) {
    if(lineMap) return row>0 && row<=sourceLines?lineMap[row-1]:-1;
    if(!options.wrap) return (int)SendMessageW(app->source,EM_LINEINDEX,row-1,0);
    int n=editor_text(),i=0;
    while(--row>0) { while(i<n && codeText[i]!='\r') i++; if(i++>=n) return -1; }
    return row<0?-1:i;
}
static void underline_range(int start,int end,int type,int tone) {
    CHARRANGE r={start,end}; CHARFORMAT2W cf={0}; cf.cbSize=sizeof cf;
    cf.dwMask=CFM_UNDERLINE|CFM_UNDERLINETYPE; cf.dwEffects=type?CFE_UNDERLINE:0; cf.bUnderlineType=(BYTE)type; cf.bUnderlineColor=(BYTE)tone;
    SendMessageW(app->source,EM_EXSETSEL,0,(LPARAM)&r); SendMessageW(app->source,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&cf);
}
static void mark_problems(int from,int through);
static void highlight(void) {
    if (!view || loading || !app->source) return;
    HWND w=app->source;
    COLORREF text=code[CODE_TEXT],paper=code[CODE_BACK];
    int n=editor_text();
    CHARRANGE sel; POINT pos;
    loading++;
    if(needScan) {
        scan_regions(n);
        RECT area={0,dip(uiEditor_gutter.y),dip(uiEditor_gutter.x+uiEditor_gutter.w),dip(ch)};
        InvalidateRect(canvas,&area,FALSE);
    }
    ITextDocument *textDoc=suspend_format(w);
    SendMessageW(w,EM_EXGETSEL,0,(LPARAM)&sel);
    SendMessageW(w,EM_GETSCROLLPOS,0,(LPARAM)&pos);
    SendMessageW(w,WM_SETREDRAW,FALSE,0);
    base_format(view-1);
    int top=(int)SendMessageW(w,EM_GETFIRSTVISIBLELINE,0,0);
    paintedFrom=max(0,top-24);
    paintedThrough=top+max(120,ch/14+40);
    int firstChar=(int)SendMessageW(w,EM_LINEINDEX,paintedFrom,0);
    int last=(int)SendMessageW(w,EM_LINEINDEX,paintedThrough,0);
    if (last<0) last=n;
    firstChar=max(firstChar,0);
    paint_range(firstChar,last,text,0); paint_range(firstChar,last,paper,1); underline_range(firstChar,last,0,0);
    for (int i=0;options.syntax && i<last;) {
        int start=i; wchar_t c=codeText[i++]; COLORREF col=text;
        if (c=='/' && codeText[i]=='*') {
            i++; while (i<n && !(codeText[i]=='*' && codeText[i+1]=='/')) i++;
            i=min(n,i+2); col=code[CODE_COMMENT];
        } else if (c=='/' && codeText[i]=='/') {
            while (i<n && codeText[i]!='\r') i++;
            col=code[CODE_COMMENT];
        } else if (c=='"' || c=='\'') {
            while (i<n && codeText[i]!='\r') {
                wchar_t q=codeText[i++];
                if (q=='\\' && i<n) i++; else if (q==c) break;
            }
            col=code[CODE_STRING];
        } else if (wordch(c) || c=='#') {
            while (i<n && wordch(codeText[i])) i++;
            wchar_t key[132];
            if (i-start>128) continue;
            swprintf_s(key,132,L" %.*s ",i-start,codeText+start);
            if (iswdigit(c)) col=code[CODE_NUMBER];
            else if (c=='#') col=code[CODE_DIRECTIVE];
            else if (wcsstr(keywords,key)) col=code[CODE_KEYWORD];
            else if (codeText[i]=='(' || (start>=2 && codeText[start-1]=='>')) col=code[CODE_CALL];
        }
        if (i>firstChar && col!=text) paint_range(start,i,col,0);
    }
    if (view==1) for (int j=0;j<=nbreak;j++) {
        int pause=j==nbreak;
        if (pause && !session.paused) continue;
        if ((pause?session.page:breaks[j].page)!=active) continue;
        int ln=pause?session.line:breaks[j].line;
        int at=row_start(ln);
        if (at<0) continue;
        int len=(int)wcscspn(codeText+at,L"\r");
        paint_range(at,at+len,blend(pause?RGB(222,174,22):RGB(230,45,65),paper,40),1);
    }
    mark_problems(firstChar,last);
    SendMessageW(w,EM_EXSETSEL,0,(LPARAM)&sel);
    SendMessageW(w,EM_SETSCROLLPOS,0,(LPARAM)&pos);
    SendMessageW(w,WM_SETREDRAW,TRUE,0);
    resume_format(textDoc);
    InvalidateRect(w,NULL,FALSE); loading--;
}
#include "semantic.inc"
#include "match.inc"
#include "find.inc"
static void reset_editor(void) {
    close_find(); revision++; textVersion++; forget_problems(); reveal_code(); needScan=1; regionCount=0;
    KillTimer(frame,44); KillTimer(frame,45); KillTimer(frame,47);
}
static void suggest(PCWSTR name,PCWSTR prefix,int length) {
    if (!name[0] || wcslen(name)<=(size_t)length || wcslen(name)>100 || _wcsnicmp(name,prefix,length) || !name[length]) return;
    if (SendMessageW(completion,LB_FINDSTRINGEXACT,(WPARAM)-1,(LPARAM)name)==LB_ERR)
        SendMessageW(completion,LB_ADDSTRING,0,(LPARAM)name);
}
static void complete(int force) {
    if (!view || (!force && GetFocus()!=app->source)) { ShowWindow(completion,SW_HIDE); return; }
    int n=editor_text(),pos=clamp(caret(),0,n),start=pos;
    if (pos && codeText[pos-1]=='(') {
        int word=pos-1; wchar_t name[64],text[500];
        while(word && wordch(codeText[word-1])) word--;
        swprintf_s(name,64,L"%.*s",min(63,pos-1-word),codeText+word);
        const struct FunctionHelp *f=function_help(name);
        if(f) { swprintf_s(text,500,L"%s    •    %s",f->syntax,f->help); note(text); }
    }
    if(!force && pos && (codeText[pos-1]=='(' || codeText[pos-1]==',')) {
        ShowWindow(completion,SW_HIDE);
        Analysis *a=analysis_input(VC_PARAMS,pos,pos);
        if(a) schedule_analysis(a);
        return;
    }
    while (start && wordch(codeText[start-1])) start--;
    PCWSTR prefix=codeText+start; int len=pos-start;
    int member=start>=6 && !wcsncmp(prefix-6,L"form->",6);
    int state=start>=6 && !wcsncmp(prefix-6,L"state.",6);
    int deref=(start && prefix[-1]=='.') || (start>1 && prefix[-2]=='-' && prefix[-1]=='>');
    if (!force && !deref && !member && !state && len<2) { ShowWindow(completion,SW_HIDE); return; }
    semanticRows=0; revision++;
    Analysis *request=analysis_input(VC_COMPLETE,pos,start);
    if (request) schedule_analysis(request);
    completeStart=start;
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
        PCWSTR scan=state?source[1]:codeText;
        int scanLimit=state?min(64000,(int)wcslen(scan)):min(n,pos+4096);
        for (int i=state?0:max(0,pos-8192);i<scanLimit && scan[i];) {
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
        editor_text();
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
    while(start && codeText[start-1]!='\r') start--;
    while(start+lead<at && (codeText[start+lead]==' ' || codeText[start+lead]=='\t')) lead++;
    while(tail>start && codeText[tail-1]==' ') tail--;
    int opens=tail>start && codeText[tail-1]=='{';
    int closes=opens && clamp(sel.cpMax,0,n)<n && codeText[clamp(sel.cpMax,0,n)]=='}';
    lead=min(lead,200);
    wchar_t text[460]; int len=0;
    text[len++]='\r';
    wmemcpy(text+len,codeText+start,lead); len+=lead;
    if(opens) for(DWORD i=0;i<options.spaces;i++) text[len++]=' ';
    int caretAt=at+len;
    if(closes) { text[len++]='\r'; wmemcpy(text+len,codeText+start,lead); len+=lead; }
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
    while(start && codeText[start-1]!='\r') if(codeText[--start]!=' ') return 0;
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
    for(int i=from;i<to;i++) if(codeText[i]=='\r') several=1;
    if(!several && !out) return 0;
    while(from && codeText[from-1]!='\r') from--;
    if(to>from && codeText[to-1]=='\r' && several) to--;
    while(to<n && codeText[to]!='\r') to++;
    static wchar_t text[CAP]; int len=0,step=(int)options.spaces;
    for(int i=from,fresh=1;i<to && len<CAP-16;) {
        if(fresh && out) { int k=0; while(k<step && i<to && codeText[i]==' ') { i++; k++; } if(!k && i<to && codeText[i]=='\t') i++; }
        else if(fresh && codeText[i]!='\r') for(int k=0;k<step;k++) text[len++]=' ';
        fresh=0;
        if(i>=to) break;
        fresh=codeText[i]=='\r'; text[len++]=codeText[i++];
    }
    if(len>=CAP-16) { note(L"Source buffer full"); return 1; }
    text[len]=0;
    if(len==to-from && !wcsncmp(text,codeText+from,len)) return 1;
    SendMessageW(app->source,EM_SETSEL,from,to);
    SendMessageW(app->source,EM_REPLACESEL,TRUE,(LPARAM)text);
    if(several) SendMessageW(app->source,EM_SETSEL,from,from+len);
    return 1;
}
static void goto_line(int row) {
    reveal_code();
    int n=editor_text(),total=1; for(int i=0;i<n;i++) total+=codeText[i]=='\r';
    int at=max(0,row_start(clamp(row,1,total)));
    SendMessageW(app->source,EM_SETSEL,at,at);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    SetFocus(app->source);
}

/* Without numbers the margin keeps its marks and folding boxes. */
enum { NUMBER_ROOM=34 };
static int gutter_width(void) { return uiEditor_gutter.w-(options.lineNumbers?0:NUMBER_ROOM); }
static int problem_on(int row);
/* Ask Rich Edit for the first visible line and actual glyph coordinates. */
static void paint_gutter(HDC dc) {
    int firstLine=(int)SendMessageW(app->source,EM_GETFIRSTVISIBLELINE,0,0);
    int total=(int)SendMessageW(app->source,EM_GETLINECOUNT,0,0);
    const Slot *g=&uiEditor_gutter;
    int top=uiEditor_document.y+nav_height(),width=gutter_width(),foldX=width-18,row=0;
    COLORREF edge=blend(code[CODE_TEXT],code[CODE_BACK],6),quiet=blend(code[CODE_TEXT],code[CODE_BACK],50);
    if(options.wrap) editor_text();
    box(dc,g->x,g->y,cw-g->x,ch-g->y,code[CODE_BACK]);
    box(dc,g->x,g->y,width,ch+g->h-uiEditorHeight,edge);
    box(dc,g->x+width-2,g->y,1,ch+g->h-uiEditorHeight,blend(code[CODE_TEXT],code[CODE_BACK],18));
    for (int n=firstLine;n<total && n<firstLine+160;n++) {
        int at=(int)SendMessageW(app->source,EM_LINEINDEX,n,0);
        if (at<0) break;
        POINT p={0}; SendMessageW(app->source,EM_POSFROMCHAR,(WPARAM)&p,at);
        int y=top+logical(p.y)+(int)(options.editorSize>16?(options.editorSize-16)*2/3:0);
        if (y>=ch) break;
        /* A wrapped line has one number. */
        int starts=!options.wrap || lineMap || !at || codeText[at-1]=='\r';
        if(!options.wrap || lineMap || !row) row=source_row(at,n)+1; else if(starts) row++;
        if (y<top-6 || !starts) continue;
        wchar_t number[16]; swprintf_s(number,16,L"%d",row);
        int stopped=view==1 && session.paused && session.page==active && session.line==row,here=row==navLine+1;
        if (view==1) for (int j=0;j<nbreak;j++) if (breaks[j].page==active && breaks[j].line==row)
            label(dc,0,y,20,18,L"●",RGB(238,80,95),1);
        if(options.lineNumbers) label(dc,15,y,38,18,number,stopped?blue:here?code[CODE_TEXT]:quiet,here?3:1);
        int r=fold_at_line(at,at+(int)SendMessageW(app->source,EM_LINELENGTH,at,0));
        if(r>=0) {
            outline(dc,foldX,y+3,12,12,quiet);
            box(dc,foldX+3,y+8,6,2,code[CODE_TEXT]);
            if(regions[r].closed) box(dc,foldX+5,y+6,2,6,code[CODE_TEXT]);
        }
        int bad=problem_on(row);
        if(bad) label(dc,0,y,20,18,L"!",bad>1?RGB(238,80,95):RGB(245,159,46),3);
        if (stopped) label(dc,0,y,22,18,L"▶",RGB(237,177,47),1);
    }
}
static void click_gutter(int x,int y) {
    POINT p={0,dip(y-uiEditor_document.y-nav_height())};
    int n=(int)SendMessageW(app->source,EM_CHARFROMPOS,0,(LPARAM)&p);
    if (n<0) return;
    if(x>=gutter_width()-21) {
        int ln=(int)SendMessageW(app->source,EM_EXLINEFROMCHAR,0,n);
        int start=(int)SendMessageW(app->source,EM_LINEINDEX,ln,0);
        int r=fold_at_line(start,start+(int)SendMessageW(app->source,EM_LINELENGTH,start,0));
        if(r>=0) outline_action(0,regions[r].open);
        return;
    }
    if(view!=1) { if(view==3) note(L"Set breakpoints in form source."); return; }
    SendMessageW(app->source,EM_SETSEL,n,n); SetFocus(app->source); toggle_breakpoint();
}
