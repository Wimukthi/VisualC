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
static void highlight(void) {
    if (!view || loading || !app->source) return;
    HWND w=app->source;
    COLORREF kw,lit,comment,call;
    int dark=GetRValue(back)<128;
    kw=dark?RGB(191,155,255):RGB(106,46,175);
    lit=dark?RGB(245,190,128):RGB(162,67,13);
    comment=dark?RGB(125,194,146):RGB(25,119,55);
    call=dark?RGB(96,210,224):RGB(0,100,156);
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
    static COLORREF lastBack[3]={CLR_INVALID,CLR_INVALID,CLR_INVALID};
    if(lastBack[view-1]!=back) { SendMessageW(w,EM_SETBKGNDCOLOR,0,back); lastBack[view-1]=back; }
    int top=(int)SendMessageW(w,EM_GETFIRSTVISIBLELINE,0,0);
    paintedFrom=max(0,top-24);
    paintedThrough=top+max(120,ch/14+40);
    int firstChar=(int)SendMessageW(w,EM_LINEINDEX,paintedFrom,0);
    int last=(int)SendMessageW(w,EM_LINEINDEX,paintedThrough,0);
    if (last<0) last=n;
    firstChar=max(firstChar,0);
    paint_range(firstChar,last,ink,0); paint_range(firstChar,last,back,1);
    for (int i=0;options.syntax && i<last;) {
        int start=i; wchar_t c=codeText[i++]; COLORREF col=ink;
        if (c=='/' && codeText[i]=='*') {
            i++; while (i<n && !(codeText[i]=='*' && codeText[i+1]=='/')) i++;
            i=min(n,i+2); col=comment;
        } else if (c=='/' && codeText[i]=='/') {
            while (i<n && codeText[i]!='\r') i++;
            col=comment;
        } else if (c=='"' || c=='\'') {
            while (i<n && codeText[i]!='\r') {
                wchar_t q=codeText[i++];
                if (q=='\\' && i<n) i++; else if (q==c) break;
            }
            col=lit;
        } else if (wordch(c) || c=='#') {
            while (i<n && wordch(codeText[i])) i++;
            wchar_t key[132];
            if (i-start>128) continue;
            swprintf_s(key,132,L" %.*s ",i-start,codeText+start);
            if (iswdigit(c)) col=lit;
            else if (c=='#' || wcsstr(keywords,key)) col=kw;
            else if (codeText[i]=='(' || (start>=2 && codeText[start-1]=='>')) col=call;
        }
        if (i>firstChar && col!=ink) paint_range(start,i,col,0);
    }
    if (view==1) for (int j=0;j<=nbreak;j++) {
        int pause=j==nbreak;
        if (pause && !session.paused) continue;
        if ((pause?session.page:breaks[j].page)!=active) continue;
        int ln=pause?session.line:breaks[j].line;
        int at=lineMap?(ln>0 && ln<=sourceLines?lineMap[ln-1]:-1):(int)SendMessageW(w,EM_LINEINDEX,ln-1,0);
        if (at<0) continue;
        int len=lineMap?(int)wcscspn(codeText+at,L"\r"):(int)SendMessageW(w,EM_LINELENGTH,at,0);
        paint_range(at,at+len,blend(pause?RGB(222,174,22):RGB(230,45,65),back,40),1);
    }
    SendMessageW(w,EM_EXSETSEL,0,(LPARAM)&sel);
    SendMessageW(w,EM_SETSCROLLPOS,0,(LPARAM)&pos);
    SendMessageW(w,WM_SETREDRAW,TRUE,0);
    resume_format(textDoc);
    InvalidateRect(w,NULL,FALSE); loading--;
}
#include "semantic.inc"
#include "find.inc"
static void reset_editor(void) {
    close_find(); revision++; reveal_code(); needScan=1; regionCount=0;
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
        static PCWSTR helperSignatures[]={L"ui_text(control, L\"text\")",L"ui_read(control, buffer, capacity)",
            L"ui_set_number(control, unsigned value)",L"ui_checked(control)",L"ui_show(form number)",
            L"ui_close(form number)",L"ui_picture(control, L\"path.png\")",L"ui_value(control)",
            L"ui_position(control, position)",L"ui_directory(control, path, directories)",L"ui_message(L\"text\")",L"ui_index(control)",
            L"ui_set_int(control, int value)",L"ui_get_int(control, &value)",L"ui_check(control, on)",L"ui_enable(control, on)",
            L"ui_visible(control, on)",L"ui_focus(control)",L"ui_select(control, index)",L"ui_add(control, L\"text\")",
            L"ui_remove(control, index)",L"ui_clear(control)",L"ui_count(control)",L"ui_item(control, index, buffer, capacity)",
            L"ui_ask(L\"question\")",L"ui_open_file(buffer, capacity, L\"Text files|*.txt\")",
            L"ui_save_file(buffer, capacity, L\"Text files|*.txt\")",L"ui_key()",L"ui_cancel()"};
        for (int i=0;i<(int)_countof(helperSignatures);i++) {
            int size=(int)wcscspn(helperSignatures[i],L"(")+1;
            if (pos>=size && !wcsncmp(codeText+pos-size,helperSignatures[i],size)) { note(helperSignatures[i]); break; }
        }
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
            PCWSTR api[]={L"ui_text",L"ui_read",L"ui_checked",L"ui_message",L"ui_set_number",L"ui_index",
                L"ui_show",L"ui_close",L"ui_value",L"ui_position",L"ui_picture",L"ui_directory",L"ui_db_move",L"ui_db_save",L"ui_db_new",L"ui_db_delete",L"ui_ax_set",L"ui_ax_get",L"ui_ax_event",
                L"ui_set_int",L"ui_get_int",L"ui_check",L"ui_enable",L"ui_visible",L"ui_focus",L"ui_select",L"ui_add",L"ui_remove",
                L"ui_clear",L"ui_count",L"ui_item",L"ui_ask",L"ui_open_file",L"ui_save_file",L"ui_key",L"ui_cancel",L"ui_db_error",L"ui_ax_call",L"ui_ax_dispatch",L"form",L"Main",L"MainState"};
            for (int j=0;j<(int)_countof(api);j++) suggest(api[j],prefix,len);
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
static void accept_completion(void) {
    int index=(int)SendMessageW(completion,LB_GETCURSEL,0,0);
    if (index<0) return;
    wchar_t word[128]; SendMessageW(completion,LB_GETTEXT,index,(LPARAM)word);
    int end=caret();
    if(end<completeStart) { ShowWindow(completion,SW_HIDE); return; }
    SetFocus(app->source);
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
        if (index<semanticRows) note(signatures[index]); return 1;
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
    int total=(int)SendMessageW(app->source,EM_GETLINECOUNT,0,0);
    int at=(int)SendMessageW(app->source,EM_LINEINDEX,clamp(row,1,total)-1,0);
    SendMessageW(app->source,EM_SETSEL,at,at);
    SendMessageW(app->source,EM_SCROLLCARET,0,0);
    SetFocus(app->source);
}

/* Ask Rich Edit for the first visible line and actual glyph coordinates. */
static void paint_gutter(HDC dc) {
    int firstLine=(int)SendMessageW(app->source,EM_GETFIRSTVISIBLELINE,0,0);
    int total=(int)SendMessageW(app->source,EM_GETLINECOUNT,0,0);
    const Slot *g=&uiEditor_gutter;
    box(dc,g->x,g->y,g->w,ch+g->h-uiEditorHeight,panel);
    box(dc,g->x+g->w-2,g->y,1,ch+g->h-uiEditorHeight,line);
    for (int n=firstLine;n<total && n<firstLine+160;n++) {
        int at=(int)SendMessageW(app->source,EM_LINEINDEX,n,0);
        if (at<0) break;
        POINT p={0}; SendMessageW(app->source,EM_POSFROMCHAR,(WPARAM)&p,at);
        int y=uiEditor_document.y+logical(p.y);
        if (y>=ch) break;
        if (y<30) continue;
        int row=source_row(at,n)+1;
        wchar_t number[16]; swprintf_s(number,16,L"%d",row);
        int stopped=view==1 && session.paused && session.page==active && session.line==row;
        if (view==1) for (int j=0;j<nbreak;j++) if (breaks[j].page==active && breaks[j].line==row)
            label(dc,0,y,20,18,L"●",RGB(238,80,95),1);
        label(dc,15,y,38,18,number,stopped?blue:muted,1);
        int r=fold_at_line(at,at+(int)SendMessageW(app->source,EM_LINELENGTH,at,0));
        if(r>=0) {
            outline(dc,54,y+3,12,12,blue);
            box(dc,57,y+8,6,2,blue);
            if(regions[r].closed) box(dc,59,y+6,2,6,blue);
        }
        if (diagVersion==revision && active==diagPage && view==diagView && diagLine==row) label(dc,0,y,20,18,L"!",RGB(245,129,66),3);
        if (stopped) label(dc,0,y,22,18,L"▶",RGB(237,177,47),1);
    }
}
static void click_gutter(int x,int y) {
    POINT p={0,dip(y-uiEditor_document.y)};
    int n=(int)SendMessageW(app->source,EM_CHARFROMPOS,0,(LPARAM)&p);
    if (n<0) return;
    if(x>=51) {
        int ln=(int)SendMessageW(app->source,EM_EXLINEFROMCHAR,0,n);
        int start=(int)SendMessageW(app->source,EM_LINEINDEX,ln,0);
        int r=fold_at_line(start,start+(int)SendMessageW(app->source,EM_LINELENGTH,start,0));
        if(r>=0) outline_action(0,regions[r].open);
        return;
    }
    if(view!=1) { if(view==3) note(L"Set breakpoints in form source."); return; }
    SendMessageW(app->source,EM_SETSEL,n,n); SetFocus(app->source); toggle_breakpoint();
}
