/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Shared by runtime.c, which creates the controls, and widgets.c, which
   draws them. The order of the kinds matches the end of the list in runtime.c. */
#pragma once
enum { W_TABS, W_PROGRESS, W_SLIDER, W_NUMBER, W_DATE, W_CALENDAR, W_LIST, W_TREE, W_RICH, W_LINK, W_STATUS };
/* Messages of these controls. Items also answer the LB_ messages of a list
   box and values the SBM_ messages of a scroll bar. */
enum {
    VCM_PAGES=WM_APP+72,            /* To the form: a page or a visible state changed. */
    VCM_GETDATE=WM_APP+80, VCM_SETDATE, /* Days since 30 December 1899, 0 for none. */
    VCM_GETCELL, VCM_SETCELL, VCM_ADDCHILD, VCM_EXPAND, VCM_RICHLOAD, VCM_RICHSAVE, VCM_RICHFORMAT,
    VCM_CHANGED
};
typedef struct { int row,column,size; wchar_t *text; const wchar_t *value; } Cell;
typedef struct { COLORREF fg,bg,field,face,accent; int dark,contrast; } Look;
typedef struct {
    int kind,low,high,step,jump,pick,align;
    int many,sortable,show,busy;
    const wchar_t *text,*columns,*link,*cue;
} WidgetInfo;
void vc_widget_class(void);
void vc_widget_open(HWND,const WidgetInfo *);
void vc_widget_look(HWND,const Look *);
/* Turns a notification of a list or tree into a button code, or -1. */
int vc_widget_notify(NMHDR *,LRESULT *);
