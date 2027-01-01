#pragma once
#include <stddef.h>
typedef struct { int optimize,strict; wchar_t name[49]; int theme,warn,symbols,major,minor,patch; } Settings;
int build_project(const char *target);
int build_workspace(unsigned id,int count,int startup,int debug,const Settings *config);
int semantic_header(const char *dir);
