/* How the controls of widgets.c look on the form that is being designed. */
static void hair(HDC dc,int x,int y,int n,int way,COLORREF c) {
    smooth_arrow(dc,(float)dip(x),(float)dip(y),dip(z(n))/2.f,way,c);
}
static void draw_preview(HDC dc,const Widget *a,int k,int x,int y,int w,int h) {
    wchar_t s[220],*ctx,*p; int n=0; COLORREF text=text_color(a),base=surface_color(),paper=back_color(a,back),soft=blend(text,base,25);
    wcscpy(s,a->text);
    int low=a->low,high=a->high?a->high:100,part=clamp(MulDiv(_wtoi(a->text)-low,100,max(1,high-low)),0,100);
    switch(k) {
    case KT_TABS: {
        int head=z(min(TAB_HEAD,a->h)),now=page_now(a)-1;
        box(dc,x,y,w,h,base); box(dc,x,y+head,w,h-head,back_color(a,base)); outline(dc,x,y+head-1,w,h-head+1,line);
        int left=x;
        for(p=wcstok_s(s,L"|",&ctx);p;p=wcstok_s(NULL,L"|",&ctx),n++) {
            int tw=z(tab_width(a,n)),on=n==now;
            box(dc,left,on?y:y+1,tw,head-(on?0:1),on?back_color(a,base):tile); outline(dc,left,on?y:y+1,tw,head-(on?0:1),line);
            if(on) { box(dc,left+1,y+head-1,tw-2,1,back_color(a,base)); box(dc,left,y,tw,2,blue); }
            caption(dc,a,left+3,y,tw-6,head,p,on?blue:text,2,0); left+=tw;
        }
        break;
    }
    case KT_PROGRESS:
        box(dc,x,y,w,h,back_color(a,tile)); box(dc,x+(a->style&524288?w/3:0),y,a->style&524288?w/3:w*part/100,h,a->color?rgb_of(a->color):RGB(26,104,213));
        if((a->style&262144) && !(a->style&524288)) { swprintf_s(s,220,L"%d%%",part); caption(dc,a,x,y,w,h,s,text,2,0); }
        break;
    case KT_SLIDER: {
        int up=a->h>a->w,number=a->style&262144?z(up?24:48):0,knob=max(4,z(8)),len=(up?h:w)-number-2*knob-2,at=len*part/100;
        COLORREF tone=a->color?rgb_of(a->color):blue;
        if(up) { box(dc,x+w/2-1,y+knob+1,3,len,soft); box(dc,x+w/2-1,y+knob+1+len-at,3,at,tone); }
        else { box(dc,x+knob+1,y+h/2-1,len,3,soft); box(dc,x+knob+1,y+h/2-1,at,3,tone); }
        int cx=up?x+w/2:x+knob+1+at,cy=up?y+knob+1+len-at:y+h/2;
        smooth_oval(dc,dip(cx-knob),dip(cy-knob),dip(2*knob),dip(2*knob),back,tone,max(1,dip(z(2))));
        if(number) caption(dc,a,up?x:x+w-number,up?y+h-number:y,up?w:number,up?number:h,a->text,text,up?2:3,0);
        break;
    }
    case KT_NUMBER:
        box(dc,x,y,w,h,paper); outline(dc,x,y,w,h,line); caption(dc,a,x+7,y,w-34,h,a->text,text,a->align,0);
        hair(dc,x+w-13,y+h/4+1,8,1,text); hair(dc,x+w-13,y+h*3/4-1,8,0,text); break;
    case KT_DATE: {
        SYSTEMTIME t; GetLocalTime(&t); int yy,mm,dd; if(swscanf(a->text,L"%d-%d-%d",&yy,&mm,&dd)==3) { t.wYear=(WORD)yy; t.wMonth=(WORD)mm; t.wDay=(WORD)dd; }
        GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,DATE_SHORTDATE,&t,NULL,s,220,NULL);
        box(dc,x,y,w,h,paper); outline(dc,x,y,w,h,line); caption(dc,a,x+7,y,w-32,h,s,text,1,0); hair(dc,x+w-z(14),y+h/2,8,0,text); break;
    }
    case KT_CALENDAR: {
        SYSTEMTIME t; GetLocalTime(&t); int yy,mm,dd; if(swscanf(a->text,L"%d-%d-%d",&yy,&mm,&dd)==3) { t.wYear=(WORD)yy; t.wMonth=(WORD)mm; t.wDay=(WORD)dd; }
        int day=t.wDay; FILETIME f; ULARGE_INTEGER u; t.wDay=1; t.wHour=t.wMinute=t.wSecond=t.wMilliseconds=0; SystemTimeToFileTime(&t,&f); FileTimeToSystemTime(&f,&t);
        DWORD start=6; GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT,LOCALE_IFIRSTDAYOFWEEK|LOCALE_RETURN_NUMBER,(wchar_t *)&start,2);
        int lead=(t.wDayOfWeek+13-(int)start)%7,month=t.wMonth;
        box(dc,x,y,w,h,paper); outline(dc,x,y,w,h,line);
        GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,0,&t,L"MMMM yyyy",s,220,NULL); caption(dc,a,x+w/5,y+h/40,w*3/5,h/8,s,text,2,0);
        hair(dc,x+w*3/14,y+h/12,8,2,text); hair(dc,x+w*11/14,y+h/12,8,3,text);
        u.LowPart=f.dwLowDateTime; u.HighPart=f.dwHighDateTime; u.QuadPart-=(ULONGLONG)lead*864000000000ull;
        for(int i=-7;i<42;i++) {
            ULARGE_INTEGER v=u; v.QuadPart+=(ULONGLONG)(i<0?i+7:i)*864000000000ull; f.dwLowDateTime=v.LowPart; f.dwHighDateTime=v.HighPart; FileTimeToSystemTime(&f,&t);
            int cx=x+4+(w-8)*((i+7)%7)/7,cy=y+h*((i+7)/7+1)/8,cw7=(w-8)/7,on=i>=0 && t.wMonth==month && t.wDay==day;
            if(i<0) { GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,0,&t,L"ddd",s,220,NULL); s[2]=0; } else swprintf_s(s,220,L"%d",t.wDay);
            if(on) box(dc,cx+1,cy,cw7-2,h/8-2,RGB(26,104,213));
            caption(dc,a,cx,cy,cw7,h/8-2,s,on?RGB(255,255,255):i<0 || t.wMonth!=month?muted:text,2,0);
        }
        break;
    }
    case KT_LIST: {
        int top=0,cols=0,wide[24],fixed=0,open=0; wchar_t heads[120],title[24][40]; wcscpy(heads,a->columns);
        box(dc,x,y,w,h,paper);
        for(p=wcstok_s(heads,L"|",&ctx);p && cols<24;p=wcstok_s(NULL,L"|",&ctx),cols++) {
            wchar_t *colon=wcsrchr(p,':'); wide[cols]=colon && iswdigit(colon[1])?_wtoi(colon+1):0; if(wide[cols]) *colon=0;
            lstrcpynW(title[cols],p,40); if(wide[cols]) fixed+=wide[cols]; else open++;
        }
        for(int i=0;i<cols;i++) if(!wide[i]) wide[i]=max(40,(a->w-22-fixed)/max(1,open));
        if(cols) { top=z(26); box(dc,x,y,w,min(top,h),tile); for(int i=0,left=0;i<cols && left<w;left+=z(wide[i++])) caption(dc,a,x+left+6,y,min(z(wide[i]),w-left)-8,top,title[i],ink,1,0); }
        for(p=wcstok_s(s,L"|",&ctx);p && top<h;p=wcstok_s(NULL,L"|",&ctx),top+=z(24)) {
            wchar_t *inner,*c=wcstok_s(p,L";",&inner); int i=0;
            for(int left=0;c && left<w && i<max(1,cols);c=wcstok_s(NULL,L";",&inner)) { int cwide=cols?z(wide[i]):w; caption(dc,a,x+left+6,y+top,min(cwide,w-left)-8,min(z(24),h-top),c,text,1,0); left+=cwide; i++; }
        }
        outline(dc,x,y,w,h,line); break;
    }
    case KT_TREE: {
        int top=2; box(dc,x,y,w,h,paper);
        for(p=wcstok_s(s,L"|",&ctx);p && top<h-4;p=wcstok_s(NULL,L"|",&ctx),top+=z(25)) {
            int deep=0; while(*p=='>') { p++; deep++; }
            int left=z(22+deep*19); if(ctx && *ctx=='>' && (int)wcsspn(ctx,L">")>deep) hair(dc,x+left-z(10),y+top+z(12),7,0,muted);
            if(left<w-10) caption(dc,a,x+left,y+top,w-left-4,min(z(25),h-top),p,text,1,0);
        }
        outline(dc,x,y,w,h,line); break;
    }
    case KT_RICH: box(dc,x,y,w,h,back); outline(dc,x,y,w,h,line); caption(dc,a,x+5,y+2,w-10,h-4,a->text,ink,1,1); break;
    case KT_LINK: { Widget u=*a; u.style|=32; if(a->back) box(dc,x,y,w,h,rgb_of(a->back)); caption(dc,&u,x,y,w,h,a->text,a->color || (a->style&S_DISABLED)?text:blue,a->align,0); break; }
    case KT_STATUS: {
        int right=x+w,parts=0; PCWSTR all[40];
        box(dc,x,y,w,h,back_color(a,tile)); box(dc,x,y,w,1,line);
        for(p=wcstok_s(s,L"|",&ctx);p && parts<40;p=wcstok_s(NULL,L"|",&ctx)) all[parts++]=p;
        for(int i=parts-1;i>0;i--) { int pw=z(22+(int)wcslen(all[i])*8); right-=pw; box(dc,right,y+4,1,h-8,line); caption(dc,a,right+z(10),y,pw-z(10),h,all[i],text,1,0); }
        if(parts) caption(dc,a,x+z(10),y,max(1,right-x-z(14)),h,all[0],text,1,0);
        break;
    }
    }
}
