#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <clang-c/Index.h>
#include "service.h"

static CXIndex indexHandle;
static CXTranslationUnit unit;
static int lastTab,lastPage;
static void unpack(CXString str,wchar_t *dst,int cap) {
    const char *p=clang_getCString(str);
    dst[0]=0;
    if (p && !MultiByteToWideChar(CP_UTF8,0,p,-1,dst,cap)) dst[0]=0;
    clang_disposeString(str);
}
static void locate(CXSourceLocation loc,Request *r) {
    CXFile f=NULL; unsigned row=0;
    clang_getSpellingLocation(loc,&f,&row,NULL,NULL);
    if (!f) return;
    wchar_t file[1024]; unpack(clang_getFileName(f),file,1024);
    PCWSTR base=wcsrchr(file,'/'); if (!base) base=wcsrchr(file,'\\');
    base=base?base+1:file;
    r->target=!_wcsicmp(base,L"Form.c")?1:!_wcsicmp(base,L"state.h")?2:0;
    r->line=row;
    _snwprintf_s(r->message,4096,_TRUNCATE,L"%s(%u)",file,row);
}
static void diagnostics(Request *r) {
    int line=0,target=0;
    wchar_t lines[4096]={0};
    for (unsigned i=0,n=clang_getNumDiagnostics(unit);i<n;i++) {
        CXDiagnostic d=clang_getDiagnostic(unit,i);
        if (clang_getDiagnosticSeverity(d)>=CXDiagnostic_Warning) {
            wchar_t msg[768]; unpack(clang_getDiagnosticSpelling(d),msg,768);
            locate(clang_getDiagnosticLocation(d),r);
            if (!line && r->target==r->tab) { line=r->line; target=r->target; }
            size_t len=wcslen(lines);
            _snwprintf_s(lines+len,4096-len,_TRUNCATE,L"%s   %s\r\n",r->message,msg);
        }
        clang_disposeDiagnostic(d);
        if (wcslen(lines)>3400) break;
    }
    r->line=line; r->target=target;
    wcscpy(r->message,*lines?lines:L"No semantic diagnostics in the current translation unit.");
}
static enum CXVisitorResult reference_hit(void *ctx,CXCursor cur,CXSourceRange range) {
    Request *r=ctx;
    (void)cur;
    unsigned row=0,col=0;
    clang_getSpellingLocation(clang_getRangeStart(range),NULL,&row,&col,NULL);
    if(!row) return CXVisit_Continue;
    size_t used=wcslen(r->message);
    if(used>3960) { wcscat(r->message,L"More matches omitted.\r\n"); return CXVisit_Break; }
    _snwprintf_s(r->message+used,4096-used,_TRUNCATE,L"%s(%u,%u)    %s\r\n",
        r->target==1?L"Form.c":L"state.h",row,col,r->choices[0]);
    r->count++;
    return CXVisit_Continue;
}
static void parameter_hint(Request *r,CXCodeCompleteResults *res) {
    for(unsigned i=0;i<res->NumResults;i++) {
        if(res->Results[i].CursorKind!=CXCursor_OverloadCandidate) continue;
        CXCompletionString c=res->Results[i].CompletionString;
        for(unsigned j=0,n=clang_getNumCompletionChunks(c);j<n;j++) {
            enum CXCompletionChunkKind k=clang_getCompletionChunkKind(c,j);
            wchar_t part[256]; unpack(clang_getCompletionChunkText(c,j),part,256);
            if(wcslen(r->message)+wcslen(part)>495) break;
            if(k==CXCompletionChunk_CurrentParameter) wcscat(r->message,L"[ ");
            wcscat(r->message,part);
            if(k==CXCompletionChunk_CurrentParameter) wcscat(r->message,L" ]");
            if(k==CXCompletionChunk_ResultType) wcscat(r->message,L" ");
        }
        return;
    }
}
static void candidates(Request *r,CXCodeCompleteResults *res) {
    unsigned weights[128];
    int prefix=(int)strlen(r->prefix);
    for (unsigned i=0;i<res->NumResults;i++) {
        CXCompletionString c=res->Results[i].CompletionString;
        if (clang_getCompletionAvailability(c)>CXAvailability_Deprecated) continue;
        unsigned weight=clang_getCompletionPriority(c);
        if (r->count==128 && weight>=weights[127]) continue;
        wchar_t name[104]={0},detail[256]={0};
        for (unsigned j=0,n=clang_getNumCompletionChunks(c);j<n;j++) {
            enum CXCompletionChunkKind k=clang_getCompletionChunkKind(c,j);
            CXString str=clang_getCompletionChunkText(c,j);
            const char *s=clang_getCString(str);
            if (k==CXCompletionChunk_TypedText && (!s || _strnicmp(s,r->prefix,prefix))) {
                clang_disposeString(str); break;
            }
            wchar_t piece[256]; unpack(str,piece,256);
            if (k==CXCompletionChunk_TypedText && wcslen(piece)<104) wcscpy(name,piece);
            if (k==CXCompletionChunk_Optional || k==CXCompletionChunk_Informative) continue;
            if (wcslen(detail)+wcslen(piece)<254) {
                wcscat(detail,piece);
                if (k==CXCompletionChunk_ResultType) wcscat(detail,L" ");
            }
        }
        if (!*name) continue;
        int idx=0;
        while (idx<r->count && weights[idx]<=weight && wcscmp(r->choices[idx],name)) idx++;
        if (idx>=128 || (idx<r->count && !wcscmp(r->choices[idx],name))) continue;
        if (r->count<128) r->count++;
        size_t shift=r->count-idx-1;
        memmove(weights+idx+1,weights+idx,shift*sizeof *weights);
        memmove(r->choices+idx+1,r->choices+idx,shift*sizeof *r->choices);
        memmove(r->detail+idx+1,r->detail+idx,shift*sizeof *r->detail);
        weights[idx]=weight; wcscpy(r->choices[idx],name); wcscpy(r->detail[idx],detail);
    }
}
__declspec(dllexport) void release_service(void) {
    if (unit) clang_disposeTranslationUnit(unit);
    if (indexHandle) clang_disposeIndex(indexHandle);
    unit=NULL; indexHandle=NULL;
}
__declspec(dllexport) int analyze(Request *r) {
    if (!indexHandle) indexHandle=clang_createIndex(0,0);
    char path[1100],state[1100];
    sprintf(path,"%s/Form.c",r->dir); sprintf(state,"%s/state.h",r->dir);
    struct CXUnsavedFile files[]={{path,r->text,(unsigned long)strlen(r->text)},
        {state,r->state,(unsigned long)strlen(r->state)}};
    if (unit && (lastPage!=r->page || lastTab!=r->tab)) { clang_disposeTranslationUnit(unit); unit=NULL; }
    lastTab=r->tab; lastPage=r->page;
    if (!unit) {
        const char *args[64]={"-xc","-std=c17","-fms-extensions","-fms-compatibility","-fms-compatibility-version=19.44","-D_MT","-Wall","-Wno-unused-parameter","-I."};
        int argc=9;
        char line[8192],*ctx;
        FILE *f=fopen("build/includes.txt","r");
        if (f && fgets(line,sizeof line,f)) for(char *p=strtok_s(line,";\n\r",&ctx);p && argc<62;p=strtok_s(NULL,";\n\r",&ctx)) {
            if(!strcmp(p,"LLVM")) {
                args[2]="-target"; args[3]="x86_64-w64-windows-gnu"; args[4]="-fms-extensions";
                args[5]="-D_WIN32_WINNT=0x0A00"; continue;
            }
            args[argc++]="-isystem"; args[argc++]=p;
        }
        if(f) fclose(f);
        unit=clang_parseTranslationUnit(indexHandle,path,args,argc,files,2,
            CXTranslationUnit_PrecompiledPreamble|CXTranslationUnit_CacheCompletionResults|
            CXTranslationUnit_KeepGoing|CXTranslationUnit_CreatePreambleOnFirstParse);
    } else if (clang_reparseTranslationUnit(unit,2,files,clang_defaultReparseOptions(unit))) {
        clang_disposeTranslationUnit(unit); unit=NULL;
    }
    if (!unit) return 0;
    PCSTR file=r->tab==2?state:path;
    if (r->mode==VC_COMPLETE || r->mode==VC_PARAMS) {
        CXCodeCompleteResults *res=clang_codeCompleteAt(unit,file,r->row,r->column,files,2,CXCodeComplete_IncludeMacros);
        if (!res) return 0;
        if(r->mode==VC_PARAMS) parameter_hint(r,res); else candidates(r,res);
        clang_disposeCodeCompleteResults(res);
    } else if (r->mode==VC_CHECK || r->mode==VC_IDLE) diagnostics(r);
    else {
        CXCursor cur=clang_getCursor(unit,clang_getLocation(unit,clang_getFile(unit,file),r->row,r->column));
        CXCursor ref=clang_getCursorReferenced(cur);
        if (r->mode==VC_REFS) {
            if(clang_Cursor_isNull(ref)) ref=cur;
            unpack(clang_getCursorSpelling(ref),r->choices[0],104);
            if(*r->choices[0]) {
                CXCursorAndRangeVisitor visitor={r,reference_hit};
                r->target=1; clang_findReferencesInFile(ref,clang_getFile(unit,path),visitor);
                if(wcslen(r->message)<3960) {
                    r->target=2; clang_findReferencesInFile(ref,clang_getFile(unit,state),visitor);
                }
            }
            if(!r->count) wcscpy(r->message,L"No references in this form or its state header.");
        } else if (r->mode==VC_DEFINITION) {
            locate(clang_getCursorLocation(clang_getCursorDefinition(cur)),r);
            if (!r->line) locate(clang_getCursorLocation(ref),r);
        } else {
            wchar_t type[512],symbol[512];
            unpack(clang_getTypeSpelling(clang_getCursorType(cur)),type,512);
            unpack(clang_getCursorDisplayName(ref),symbol,512);
            swprintf_s(r->message,4096,L"%s    %s",symbol,type);
        }
    }
    return 1;
}
