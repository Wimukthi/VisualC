#pragma once
enum { VC_COMPLETE, VC_CHECK, VC_DEFINITION, VC_INFO, VC_IDLE, VC_PARAMS, VC_REFS };
typedef struct {
    int mode,row,column,page,tab,serial,pos,start,target,line,count;
    char dir[1024],prefix[256];
    char *text,*state;
    wchar_t choices[128][104],detail[128][256],message[4096];
} Request;
