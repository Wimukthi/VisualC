#pragma once
enum { VC_COMPLETE, VC_CHECK, VC_DEFINITION, VC_INFO, VC_IDLE, VC_PARAMS, VC_REFS };
/* One mistake. Positions count UTF-16 units in the text that was sent. */
enum { PROBLEMS=64 };
typedef struct { int start,end,line,column,error,fixable,fixStart,fixEnd,safety; wchar_t text[300],fix[120]; } Problem;
typedef struct {
    int mode,row,column,page,tab,serial,pos,start,target,line,count;
    int stamp,problemCount;
    char dir[1024],prefix[256],file[72]; /* file replaces Form.c for other sources. */
    char *text,*state;
    wchar_t choices[128][104],detail[128][256],message[4096];
    Problem problems[PROBLEMS];
} Request;
