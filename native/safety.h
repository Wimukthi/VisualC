/* Only the memory check includes this file, never a real build. It tells the
   analyzer that memory can run out, and compares the length of a text with
   the array that receives it. */
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <malloc.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wgcc-compat"
#define VC_TRY(call) (__extension__({ void *vc_memory=(call); if(!vc_memory) (void)0; vc_memory; }))
#define malloc(n) VC_TRY((malloc)(n))
#define calloc(n,size) VC_TRY((calloc)(n,size))
#define realloc(p,n) VC_TRY((realloc)(p,n))
#define _wfopen(path,mode) ((void)(path),(void)(mode),fopen("",""))
#define VC_BYTES(d) __builtin_object_size(d,1)
#define VC_KNOWN(d) (VC_BYTES(d)!=(size_t)-1 && VC_BYTES(d))
#define VC_WARN(test,words) __attribute__((diagnose_if(test,words,"warning")))
#define VC_COPY(name,T,len) static inline __attribute__((overloadable,always_inline)) void name(const T *const d __attribute__((pass_object_size(1))),const T *s) \
    VC_WARN(VC_KNOWN(d) && __builtin_constant_p(len(s)) && (len(s)+1)*sizeof(T)>VC_BYTES(d),"[text too long]") \
    VC_WARN(VC_KNOWN(d) && !__builtin_constant_p(len(s)),"[text of any length]") { (void)d; (void)s; }
VC_COPY(vc_narrow,char,__builtin_strlen)
VC_COPY(vc_wide,wchar_t,__builtin_wcslen)
static inline __attribute__((overloadable,always_inline)) void vc_room(const void *const d __attribute__((pass_object_size(1))),size_t bytes)
    VC_WARN(VC_KNOWN(d) && bytes>VC_BYTES(d),"[size too large]") { (void)d; (void)bytes; }
#define strcpy(d,s) (vc_narrow(d,s),(strcpy)(d,s))
#define wcscpy(d,s) (vc_wide(d,s),(wcscpy)(d,s))
#define swprintf(d,n,...) (vc_room(d,(n)*sizeof(wchar_t)),(swprintf)(d,n,__VA_ARGS__))
#pragma clang diagnostic pop
